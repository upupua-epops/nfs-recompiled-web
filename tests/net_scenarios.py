#!/usr/bin/env python3
"""NET-4E15: run existing component harnesses; never bootstrap a racing world."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import time
import uuid

ROOT = Path(__file__).resolve().parents[1]
EXIT = {"PASS": 0, "FAIL": 1, "TIMEOUT": 2, "NOT_REPRODUCIBLE": 3,
        "INFRASTRUCTURE_ERROR": 4}
PARTS = ("source", "redistribute", "done", "scene", "config", "input")
NATIVE = {
    "sessions": "Create49e5f0, Join49e9d0/49ea70/49e800, Leave4a65e0/rejoin, whole Start49abd0 rejects before readiness",
    "transport": "Existing Winsock/virtual TCP adapter only; opaque test payloads, no native EA protocol execution",
    "readiness": "Original catalog/menu Ready461270; whole Start49abd0 calls49acb1/49acc0; native barrier4a6a10/callback4a6c40",
    "source": "Original source-loop fragment of49bab0, calls49bb07/49bb83 (15+i); not whole Loading",
    "redistribute": "Original redistribution-loop fragment of49bab0, calls49bc3b/49bc5c (23+i)",
    "done": "Original argument/CALL fragment49acea (31); not whole caller49acd0",
    "scene": "Original argument/CALL fragment474cae (13); not scene/world creation",
    "config": "Whole original configuration4c5e80 with calls4c5f05/4c5f9e (3/4)",
    "input": "Original input setup4c63c0/4c63f0 with calls4c6429/4c64c8 (5/6); no active producer/consumer world",
}
UNAVAILABLE = {
    "early_race_results": "No continuous native world/live POST confirmation path; action3/barrier11 is not action4/barrier32.",
    "client_leaves_race": "No native racing Quit/input/world continuation path; transport close is a different scenario.",
    "post_continue_freeze": "No complete native world/Pause/Continue cycle or live two-critical-section wait capture (NET-4E11).",
    "pause_continue": "Native world/input consumer and live pause UI are not executable in this harness.",
    "full_race": "Continuous driver/resource/world/input/rendering bootstrap is unavailable; unbound _THRASH_setstate@8 precedes world.",
}


def digest(path):
    h = hashlib.sha256()
    with Path(path).open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def read_json(path):
    return json.loads(Path(path).read_text())


def require(value, message):
    if not value:
        raise AssertionError(message)


def validate_readiness(data, n):
    require(data["pass"] is True and data["n"] == n and data["mode"] == "C", "Wrong readiness result/profile")
    require(data["fullStartComplete"] is True, "Whole original Start did not complete")
    require(len(data["prepared"]) == n and len(data["startResults"]) == n, "Missing native endpoint")
    require(sorted(r["state"]["localMachine"] for r in data["prepared"]) == list(range(n)), "Native machine identities differ")
    require(all(r["result"] == 1 for r in data["startResults"].values()), "Native Start returned a failure")
    snapshots = data["snapshots"]
    require(len(snapshots) == n, "Missing readiness snapshots")
    for s in snapshots:
        require(s["barriers"]["calls"] == s["barriers"]["scopeExits"] == 2, "Readiness calls/exits differ")
        require(all(s["barriers"]["waitOutcomes"][k] == 0 for k in
                    ("timeoutBranches", "inactivePeerBranches", "cancelBranches")), "Non-success barrier exit")
    for ack in snapshots[0]["candidate"]["acks"]:
        require(ack["published"][1:n] == ack["consumed"][1:n] == [1] * (n - 1), "Readiness ACK accounting differs")
    require(len(snapshots[0]["candidate"]["acks"]) == 2, "Missing ACK leg")
    for s in snapshots[1:]:
        require(len(s["clientCandidate"]["legs"]) == 2, "Missing client leg")
        for leg in s["clientCandidate"]["legs"]:
            require(all(leg[k] == 1 for k in ("callbacks", "requests", "consumed", "replies", "returns")), "CLIENT native leg incomplete")
    require(len(data["completedLinks"]) == n - 1, "Missing transport link proof")
    for link in data["completedLinks"]:
        require(link["requests"] == link["replies"] == 2 and link["hostQueued"] == link["clientQueued"] == 0, "Readiness link incomplete")


def validate_result(scenario, n, data, timeline=None, part=None):
    """Independent acceptance checks, in addition to the unchanged runner asserts."""
    if scenario == "transport":
        require(n == 3 and len(data) == 3, "Transport requires all three original modes at N3")
        require({r["mode"] for r in data} == {"automatic", "mixed", "fixed-clients"}, "Missing transport mode")
        for row in data:
            require(row["fourthRejected"] and row["EAExecuted"] is False and row["VMPolicyChanged"] is False, "Transport contract changed")
            require(len(row["processes"]) == 5, "Missing initial/rejoin process")
            require(all(p["wireEvents"] > 0 for p in row["processes"]), "Missing transport evidence")
        return []
    require(data["pass"] is True and data["n"] == n, "Runner did not assert this scenario passed")
    if scenario == "sessions":
        require(data["nativeStartReached"] and data["raceBarriersReached"] is False, "Session/preflight coverage differs")
        rows = data["snapshot"]
        require(len(rows) == len(data["attempts"]) == n, "Missing session endpoint")
        require(sorted(r["state"]["localMachine"] for r in rows) == list(range(n)), "Missing native machine")
        reference = rows[0]["state"]
        for row in rows:
            state = row["state"]
            require(state["machineCount"] == n and state["optionsRaw"] == reference["optionsRaw"] and
                    state["sharedSessionHashExcludingLocalMachine"] == reference["sharedSessionHashExcludingLocalMachine"], "Session mismatch")
        for attempt in data["attempts"]:
            require(attempt["start"]["result"] == 0 and attempt["start"]["preflight"]["barrierCalls"] == 0, "Unexpected preflight result")
        require(len(data["streams"]) == n, "Missing initial/rejoin streams")
        require(timeline and any(e.get("op") == 6 for e in timeline["timeline"]), "Native Leave not observed")
        return []
    validate_readiness(data, n)
    if scenario == "readiness":
        return [1, 1]
    load = data["loading"]
    phases = {"source": list(range(15, 15+n)), "redistribute": list(range(23, 23+n)),
              "done": [31], "scene": [13], "config": [3, 4], "input": [5, 6]}[part]
    require(load["kind"] == part and load["completed"] == phases and not load["wholeLoadingExecuted"], "Loading coverage mismatch")
    require(not load["errors"] and len(load["results"]) == n and len(load["snapshots"]) == n, "Loading endpoint failed")
    for i, s in enumerate(load["snapshots"]):
        for phase in phases:
            for group in (s["diagnosis"]["phases"][phase], s["groupPolicy"]["phases"][phase]):
                require(group["calls"] == group["returns"] == 1, "Native component did not return once")
            g = s["groupPolicy"]["phases"][phase]
            require(g["exits"] == 1, "Component scope did not exit")
            if i == 0:
                require(g["ackPublished"][1:n] == g["ackConsumed"][1:n] == [1] * (n-1), "Loading ACK accounting differs")
            else:
                require(all(g[k] == 1 for k in ("callbacks", "published", "consumed", "replies")), "Loading CLIENT incomplete")
        if part == "config" and i:
            require(s["diagnosis"]["configChunks"] == 11 and s["diagnosis"]["configBytes"] == 2192, "Configuration transfer incomplete")
            require(s["diagnosis"]["configHexBeforeLocalRestore"] == load["snapshots"][0]["diagnosis"]["configHexBeforeLocalRestore"], "Native configuration bytes differ")
        if part == "input":
            require(s["diagnosis"]["inputCredit"] == 3 and s["diagnosis"]["inputEnabledAfterReturn"] == 0, "Input initialization differs")
    return [1, 1] + phases


def progress(data):
    """Last recorded checkpoints, deliberately not labelled live PCs."""
    if not isinstance(data, dict):
        return []
    snapshots = data.get("loading", {}).get("snapshots", data.get("snapshots", []))
    prepared = data.get("prepared", [])
    rows = []
    for i, s in enumerate(snapshots):
        native = prepared[i]["state"] if i < len(prepared) else {}
        rows.append({"machine": native.get("localMachine"), "host": native.get("host"),
                     "lastRecordedCheckpoints": [t["latest"] for t in s.get("transition", {}).get("threads", [])],
                     "transport": s.get("transition", {}).get("transport"),
                     "barriers": {k: s.get("barriers", {}).get(k) for k in ("calls", "scopeExits")}})
    if not rows:
        for r in data.get("snapshot", []):
            rows.append({"machine": r["state"]["localMachine"], "host": r["state"]["host"],
                         "preflight": r.get("preflight"), "vmSample": r.get("vm")})
    return rows


def execute(command, directory, timeout, capture):
    directory.mkdir()
    raw = directory / "raw"
    raw.mkdir()
    env = dict(os.environ)
    env["NFS_SCENARIO_CAPTURE"] = str(raw)
    env["NODE_OPTIONS"] = (env.get("NODE_OPTIONS", "") + ' --require="' + str(capture) + '"').strip()
    began = time.monotonic()
    expired = False
    with (directory / "stdout.log").open("wb") as stdout, (directory / "stderr.log").open("wb") as stderr:
        child = subprocess.Popen(command, cwd=ROOT, env=env, stdout=stdout, stderr=stderr, start_new_session=True)
        try:
            code = child.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            expired = True
            os.killpg(child.pid, signal.SIGTERM)
            try:
                code = child.wait(timeout=2)
            except subprocess.TimeoutExpired:
                os.killpg(child.pid, signal.SIGKILL)
                code = child.wait()
        finally:
            # Only descendants of this invocation; never touch an existing relay.
            try:
                os.killpg(child.pid, signal.SIGTERM)
            except ProcessLookupError:
                pass
    return {"command": command, "exitCode": code, "watchdogExpired": expired,
            "durationSeconds": time.monotonic()-began}


def captured_progress(folder):
    rows = []
    for path in sorted((folder / "raw").glob("*.jsonl")):
        row = {"capture": path.name, "machine": None, "lastRecordedCheckpoints": []}
        try:
            with path.open() as source:
                for line in source:
                    event = json.loads(line)
                    message = event.get("message", {})
                    if event.get("event") == "spawn":
                        row["processPID"] = event["pid"]
                    if message.get("snapshotId"):
                        value = message["value"]
                        row["lastRecordedCheckpoints"] = [t["latest"] for t in value.get("transition", {}).get("threads", [])]
                        row["transport"] = value.get("transition", {}).get("transport")
                        row["receiptMonotonicMs"] = event["receiptMonotonicMs"]
            with path.with_suffix(".stdout").open(errors="replace") as source:
                for line in source:
                    if line.startswith("NET4D1-RESULT "):
                        result = json.loads(line[len("NET4D1-RESULT "):])
                        row["machine"] = result["state"]["localMachine"]
                        row["host"] = result["state"]["host"]
                        row["lastCommandResult"] = {k: result[k] for k in ("id", "result")}
            with path.with_suffix(".stderr").open(errors="replace") as source:
                errors = []
                for line in source:
                    if any(tag in line for tag in ("NET4D1-UNAVAILABLE", "Assertion failed", "RuntimeError:", "relay startup timeout")):
                        if len(errors) < 4:
                            errors.append(line.strip())
                row["nativeDiagnostics"] = errors
        except (OSError, ValueError, KeyError, TypeError):
            row["incompleteCapture"] = True
        rows.append(row)
    return rows


def classify(run, folder, scenario, n, part=None):
    stderr = (folder / "stderr.log").read_text(errors="replace")
    data, last = None, []
    try:
        data = read_json(folder / "harness" / ("results.json" if scenario == "transport" else "result.json"))
        last = progress(data)
    except (OSError, ValueError, KeyError, TypeError, IndexError):
        pass
    if not last:
        last = captured_progress(folder)
    if run["watchdogExpired"]:
        return "TIMEOUT", "Supervisor wall-time budget expired; no native success inferred", [], last
    if "NET4E15-CAPTURE-ERROR" in stderr:
        return "INFRASTRUCTURE_ERROR", "Raw capture failed", [], last
    if run["exitCode"] != 0:
        if re.search(r"(?:bootstrap|init|relay startup) timeout", stderr, re.I):
            status = "INFRASTRUCTURE_ERROR"
        elif re.search(r"(?:command timeout|timed out)", stderr, re.I):
            status = "TIMEOUT"
        elif "AssertionError" in stderr:
            status = "FAIL"
        else:
            status = "INFRASTRUCTURE_ERROR"
        return status, f"Original runner exited {run['exitCode']}; see stderr.log", [], last
    if data is None:
        return "INFRASTRUCTURE_ERROR", "Runner exited zero without readable result evidence", [], last
    try:
        timeline = read_json(folder / "harness" / "timeline.json") if scenario == "sessions" else None
        phases = validate_result(scenario, n, data, timeline, part)
        return "PASS", "Original runner assertions and scenario-specific evidence checks passed", phases, progress(data)
    except AssertionError as e:
        return "FAIL", str(e), [], last
    except (OSError, ValueError, KeyError, TypeError, IndexError) as e:
        return "INFRASTRUCTURE_ERROR", f"Missing/incompatible result evidence: {e}", [], last


def node_path(explicit=None):
    if explicit:
        return str(Path(explicit).resolve())
    found = shutil.which("node")
    if found:
        return found
    candidates = sorted((Path(os.environ.get("NFS_EMSDK", ROOT / ".build-tools/emsdk")) / "node").glob("*/bin/node"))
    if len(candidates) != 1:
        raise ValueError("Select the existing Node executable with --node")
    return str(candidates[0])


def capture_complete(folder, expected):
    records = sorted((folder / "raw").glob("*.jsonl"))
    if len(records) != expected:
        return False
    for path in records:
        first = last = None
        try:
            with path.open() as source:
                for line in source:
                    event = json.loads(line)
                    if first is None:
                        first = event
                    last = event
        except (OSError, ValueError, TypeError):
            return False
        if not first or first.get("event") != "spawn" or last.get("event") != "close":
            return False
        if last.get("code") not in (0, None) or last.get("signal") not in (None, "SIGTERM"):
            return False
        if not all(path.with_suffix(suffix).is_file() for suffix in (".stdout", ".stderr")):
            return False
    return True


def preflight(profile, name):
    spec = profile["profiles"][name]
    for relative, sha in spec["sha256"].items():
        if digest(ROOT / relative) != sha:
            raise ValueError("Pinned input changed: " + relative)
    if name in ("readiness", "loading") and not (ROOT / spec["assets"]).is_dir():
        raise ValueError("Missing immutable resource directory")
    return spec


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scenario", required=True, choices=("sessions", "transport", "readiness", "loading", *UNAVAILABLE))
    parser.add_argument("--players", type=int, choices=(2, 3, 4, 8), required=True)
    parser.add_argument("--component", choices=("all", *PARTS), default="all", help="Loading components only; never whole Loading")
    parser.add_argument("--output", type=Path, help="New directory strictly inside local/; never overwritten")
    parser.add_argument("--node")
    parser.add_argument("--timeout", type=float, default=120, help="Supervisor seconds per original runner; no guest timeout change")
    parser.add_argument("--profile", type=Path, default=ROOT / "tests/net_scenarios_profiles.json")
    args = parser.parse_args(argv)
    if not (0 < args.timeout < float("inf")):
        parser.error("--timeout must be finite and positive")
    if args.component != "all" and args.scenario != "loading":
        parser.error("--component applies only to loading")
    directory = (args.output or ROOT / "local" / ("net4e15-" + args.scenario + "-" + uuid.uuid4().hex[:12])).resolve()
    if ROOT / "local" not in directory.parents or directory.exists():
        parser.error("--output must be a new directory strictly inside local/")
    directory.mkdir(parents=True)
    began = time.monotonic()
    report = {"schema": 1, "scenario": args.scenario, "players": args.players,
              "status": "INFRASTRUCTURE_ERROR", "cause": "Not started", "runs": [],
              "worldExecuted": False, "logs": str(directory), "componentsExecuted": [], "barriersChecked": [],
              "nativeComponentsVerified": [], "adapterSHA256": digest(__file__)}
    try:
        unavailable = UNAVAILABLE.get(args.scenario)
        if args.scenario == "transport" and args.players != 3:
            unavailable = "The existing standalone transport runner exercises exactly three endpoints; no N substitution is allowed."
        if unavailable:
            report.update(status="NOT_REPRODUCIBLE", cause=unavailable)
        else:
            profile = read_json(args.profile)
            require(profile["schema"] == 1, "Unknown profile schema")
            spec = preflight(profile, args.scenario)
            node = node_path(args.node)
            report["profile"] = {"name": spec["name"], "sha256": spec["sha256"], "node": node,
                                 "manifestSHA256": digest(args.profile), "captureSHA256": digest(ROOT / "experiments/net4e15/capture.cjs")}
            parts = (PARTS if args.component == "all" else (args.component,)) if args.scenario == "loading" else (None,)
            for part in parts:
                folder = directory / (part or args.scenario)
                native = folder / "harness"
                command = [node, str(ROOT / spec["runner"]), str(ROOT / spec["binary"])]
                if args.scenario == "transport":
                    command += [str(native), "1"]
                else:
                    command += [str(ROOT / spec["fixture"])]
                    if args.scenario != "sessions":
                        command += [str(ROOT / spec["assets"])]
                    command += [str(native), str(args.players)]
                    if args.scenario != "sessions":
                        command += ["C"]
                    if part:
                        command += ["1", part, "request-first"]
                run = execute(command, folder, args.timeout, ROOT / "experiments/net4e15/capture.cjs")
                status, cause, phases, last = classify(run, folder, args.scenario, args.players, part)
                complete = capture_complete(folder, 15 if args.scenario == "transport" else args.players)
                if status == "PASS" and not complete:
                    status, cause = "INFRASTRUCTURE_ERROR", "Missing/failed child lifecycle or incomplete raw capture"
                run.update(status=status, cause=cause, component=part or args.scenario, lastProgress=last,
                           barriersChecked=phases, logs=str(folder), rawCaptureComplete=complete,
                           requestedNativeScope=NATIVE[part or args.scenario])
                report["runs"].append(run)
                report["status"], report["cause"] = status, cause
                if status != "PASS":
                    break
                report["componentsExecuted"].append(part or args.scenario)
                report["nativeComponentsVerified"].append(NATIVE[part or args.scenario])
                report["barriersChecked"].extend(phases)
    except (OSError, ValueError, KeyError, TypeError, AssertionError) as e:
        report.update(status="INFRASTRUCTURE_ERROR", cause=str(e))
    report["durationSeconds"] = time.monotonic()-began
    report["traceFiles"] = [{"path": str(p.relative_to(directory)), "bytes": p.stat().st_size,
                             "sha256": digest(p)} for p in sorted(directory.rglob("*")) if p.is_file()]
    (directory / "summary.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({k: report[k] for k in ("status", "scenario", "players", "componentsExecuted", "barriersChecked", "durationSeconds", "cause", "logs")}, separators=(",", ":")))
    return EXIT[report["status"]]


if __name__ == "__main__":
    raise SystemExit(main())
