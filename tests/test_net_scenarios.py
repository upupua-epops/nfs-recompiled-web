"""Adapter contract tests. Result doubles are parser inputs, never EA/VM inputs."""
import contextlib
import copy
import importlib.util
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest

SPEC = importlib.util.spec_from_file_location("net_scenarios", Path(__file__).with_name("net_scenarios.py"))
runner = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(runner)


def readiness(n=3):
    snapshots = [{"barriers": {"calls": 2, "scopeExits": 2,
                              "waitOutcomes": dict.fromkeys(("timeoutBranches", "inactivePeerBranches", "cancelBranches"), 0)},
                  "candidate": {"acks": [{"published": [0]+[1]*(n-1), "consumed": [0]+[1]*(n-1)} for _ in range(2)]},
                  "clientCandidate": {"legs": [dict.fromkeys(("callbacks", "requests", "consumed", "replies", "returns"), 1) for _ in range(2)]}}
                 for _ in range(n)]
    return {"pass": True, "n": n, "mode": "C", "fullStartComplete": True,
            "prepared": [{"state": {"localMachine": i, "host": int(i == 0)}} for i in range(n)],
            "startResults": {str(i): {"result": 1} for i in range(n)}, "snapshots": snapshots,
            "completedLinks": [dict(requests=2, replies=2, hostQueued=0, clientQueued=0) for _ in range(n-1)]}


class Scenarios(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="net4e15-test-")
        self.addCleanup(self.tmp.cleanup)
        self.path = Path(self.tmp.name)
        (self.path / "harness").mkdir()
        (self.path / "stderr.log").write_text("")
        self.run = {"exitCode": 0, "watchdogExpired": False}

    def put(self, data):
        (self.path / "harness/result.json").write_text(json.dumps(data))

    def classify(self):
        return runner.classify(self.run, self.path, "readiness", 3)[0]

    def test_success_requires_native_evidence(self):
        self.put(readiness())
        self.assertEqual(self.classify(), "PASS")
        data = readiness()
        data["snapshots"][0]["candidate"]["acks"][1]["consumed"][2] = 0
        self.put(data)
        self.assertEqual(self.classify(), "FAIL")

    def test_all_supported_sizes(self):
        for n in (2, 3, 4, 8):
            with self.subTest(n=n):
                self.assertEqual(runner.validate_result("readiness", n, readiness(n)), [1, 1])

    def test_zero_exit_is_not_pass(self):
        self.assertEqual(self.classify(), "INFRASTRUCTURE_ERROR")
        self.put({"pass": False})
        self.assertEqual(self.classify(), "FAIL")

    def test_runner_errors_are_not_hidden_by_valid_results(self):
        self.put(readiness())
        self.run["exitCode"] = 1
        for text, status in [("AssertionError: native invariant", "FAIL"),
                             ("Error: Native bootstrap timeout", "INFRASTRUCTURE_ERROR"),
                             ("Error: Native command timeout", "TIMEOUT"),
                             ("listen EPERM", "INFRASTRUCTURE_ERROR")]:
            (self.path / "stderr.log").write_text(text)
            self.assertEqual(self.classify(), status)

    def test_supervisor_timeout_preserves_partial_progress(self):
        self.put(readiness())
        self.run["watchdogExpired"] = True
        status, _, _, last = runner.classify(self.run, self.path, "readiness", 3)
        self.assertEqual(status, "TIMEOUT")
        self.assertEqual(len(last), 3)

    def test_malformed_and_missing_evidence(self):
        (self.path / "harness/result.json").write_text("{broken")
        self.assertEqual(self.classify(), "INFRASTRUCTURE_ERROR")
        self.put({"pass": True, "n": 3})
        self.assertEqual(self.classify(), "INFRASTRUCTURE_ERROR")

    def test_invariant_mutations(self):
        for mutation in [lambda d: d.update(fullStartComplete=False),
                         lambda d: d["prepared"][1]["state"].update(localMachine=0),
                         lambda d: d["startResults"]["1"].update(result=0),
                         lambda d: d["snapshots"][1]["clientCandidate"]["legs"][0].update(replies=2),
                         lambda d: d["snapshots"][0]["barriers"]["waitOutcomes"].update(cancelBranches=1)]:
            data = readiness()
            mutation(data)
            self.put(data)
            self.assertEqual(self.classify(), "FAIL")

    def test_unavailable_never_starts_process_and_stdout_is_compact(self):
        from unittest.mock import patch
        for scenario in runner.UNAVAILABLE:
            output = io.StringIO()
            with patch.object(runner, "execute", side_effect=AssertionError("must not execute")), contextlib.redirect_stdout(output):
                code = runner.main(["--scenario", scenario, "--players", "3"])
            self.assertEqual(code, 3)
            self.assertEqual(len(output.getvalue().splitlines()), 1)
            self.assertLess(len(output.getvalue()), 1200)
            summary = json.loads(output.getvalue())
            self.assertEqual(summary["status"], "NOT_REPRODUCIBLE")
            self.assertFalse(summary["componentsExecuted"])
            self.assertFalse(runner.read_json(Path(summary["logs"])/"summary.json")["worldExecuted"])

    def test_unsupported_transport_size(self):
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(runner.main(["--scenario", "transport", "--players", "8"]), 3)
        self.assertIn("exactly three", out.getvalue())

    def test_input_pinning(self):
        path = self.path / "input"
        path.write_bytes(b"unchanged fixture")
        profile = {"profiles": {"sessions": {"sha256": {str(path): runner.digest(path)}}}}
        self.assertEqual(runner.preflight(profile, "sessions"), profile["profiles"]["sessions"])
        path.write_bytes(b"modified")
        with self.assertRaisesRegex(ValueError, "Pinned input changed"):
            runner.preflight(profile, "sessions")

    def test_fresh_directory_required(self):
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            runner.main(["--scenario", "readiness", "--players", "3", "--output", str(runner.ROOT/"local")])

    def test_truncated_capture_is_not_complete(self):
        raw = self.path / "raw"
        raw.mkdir()
        (raw / "child.jsonl").write_text('{"event":"spawn"}\n{"event":')
        self.assertFalse(runner.capture_complete(self.path, 1))

    def test_timeout_does_not_truncate_controller_logs(self):
        code = "import sys,time;print('before timeout',flush=True);sys.stderr.write('retained error\\n');sys.stderr.flush();time.sleep(30)"
        out = self.path / "timeout"
        result = runner.execute([sys.executable, "-c", code], out, 0.15, runner.ROOT/"experiments/net4e15/capture.cjs")
        self.assertTrue(result["watchdogExpired"])
        self.assertIn("before timeout", (out/"stdout.log").read_text())
        self.assertIn("retained error", (out/"stderr.log").read_text())

    def test_loading_is_independent_components(self):
        data = readiness()
        phases = [15, 16, 17]
        snapshots = []
        for i in range(3):
            group = [dict(calls=1, returns=1, exits=1, callbacks=1, published=1, consumed=1, replies=1,
                          ackPublished=[0, 1, 1], ackConsumed=[0, 1, 1]) for _ in range(32)]
            snapshots.append({"diagnosis": {"phases": copy.deepcopy(group)}, "groupPolicy": {"phases": group}})
        data["loading"] = dict(kind="source", completed=phases, wholeLoadingExecuted=False,
                               errors={}, results={str(i): 0 for i in range(3)}, snapshots=snapshots)
        self.assertEqual(runner.validate_result("loading", 3, data, part="source"), [1, 1, 15, 16, 17])
        data["loading"]["wholeLoadingExecuted"] = True
        with self.assertRaises(AssertionError):
            runner.validate_result("loading", 3, data, part="source")

    def test_raw_child_capture_is_complete_and_nontransforming(self):
        node = runner.node_path()
        child = self.path / "child.cjs"
        child.write_text("process.stdout.write('x'.repeat(1100000));process.stderr.write('raw-stderr');process.send({testOnly:'no VM'});process.disconnect();")
        parent = self.path / "parent.cjs"
        parent.write_text("require('node:child_process').fork("+json.dumps(str(child))+",[],{stdio:['ignore','pipe','pipe','ipc']});")
        out = self.path / "capture"
        result = runner.execute([node, str(parent)], out, 10, runner.ROOT/"experiments/net4e15/capture.cjs")
        self.assertEqual(result["exitCode"], 0)
        self.assertTrue(runner.capture_complete(out, 1))
        self.assertEqual(next((out/"raw").glob("*.stdout")).read_bytes(), b"x"*1100000)
        self.assertEqual(next((out/"raw").glob("*.stderr")).read_bytes(), b"raw-stderr")
        events = [json.loads(line) for line in next((out/"raw").glob("*.jsonl")).read_text().splitlines()]
        self.assertEqual([e["event"] for e in events], ["spawn", "ipc", "close"])
        self.assertEqual(events[1]["message"], {"testOnly": "no VM"})


if __name__ == "__main__":
    unittest.main()
