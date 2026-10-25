#!/usr/bin/env python3
"""Check real Safari graphics startup through an already running safaridriver."""
import argparse
import base64
import json
from pathlib import Path
import time
from urllib.error import HTTPError
from urllib.request import Request, urlopen


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--session", help="Reuse an existing WebDriver session instead of creating one")
    parser.add_argument("--directory", type=Path, default=Path("build/web-perf"))
    parser.add_argument("--page-path", choices=["/nfs3hp.html", "/modern-preview/nfs3hp.html"], default="/nfs3hp.html")
    parser.add_argument("--log-view", choices=["batched", "immediate"], default="batched")
    parser.add_argument("--observe-seconds", type=int, default=60,
                        help="Observe actual game execution after Start (default: 60)")
    parser.add_argument("--start-via-script", action="store_true",
                        help="Diagnostic DOM click; does not validate native input or audio activation")
    args = parser.parse_args()
    driver = "http://127.0.0.1:4444"

    def request(endpoint, data=None, method=None):
        req = Request(driver + endpoint,
                      data=json.dumps(data).encode() if data is not None else None,
                      headers={"Content-Type": "application/json"},
                      method=method or ("POST" if data is not None else "GET"))
        try:
            with urlopen(req, timeout=40) as response:
                return json.load(response)["value"]
        except HTTPError as error:
            raise RuntimeError(error.read().decode()) from error

    session = args.session
    if not session:
        session = request("/session", {"capabilities": {"alwaysMatch": {"browserName": "safari"}}})["sessionId"]
    print("Safari WebDriver session:", session, flush=True)
    base = "/session/" + session
    project = Path(__file__).resolve().parents[1]
    build_id = json.loads((args.directory / "build-info.json").read_text())["id"]
    output = project / "local/web-build-logs" / (build_id + "-" + args.log_view + ("-safari-script" if args.start_via_script else "-safari"))
    script = """return {
        status: document.getElementById('status').textContent,
        build: document.getElementById('build').textContent,
        ready: !document.getElementById('start').disabled,
        hidden: document.hidden,
        focused: document.hasFocus(),
        performance: window.nfsPerformance?.snapshots || [],
        log: typeof logLines !== 'undefined' ? logLines.join('\\n') : document.getElementById('log').value
    };"""

    def snapshot():
        return request(base + "/execute/sync", {"script": script, "args": []})

    def fatal(state):
        return any(token in state["log"] for token in (
            "Assertion failed:", "Unsupported guest instruction", "ReferenceError:", "context lost", "[browser error]",
            "[unhandled rejection]", "captured an uncaught exception", "[process] ExitProcess(", "Exit code:"))

    try:
        request(base + "/window/rect", {"x": 100, "y": 80, "width": 1100, "height": 900})
        request(base + "/url", {"url": "http://127.0.0.1:8001" + args.page_path + "?logView=" + args.log_view})
        for _ in range(30):
            state = snapshot()
            if state["ready"] or "failed" in state["status"].lower() or "mismatch" in state["status"].lower():
                break
            time.sleep(1)
        if state["ready"] and (state["hidden"] or not state["focused"]):
            handle = request(base + "/window")
            request(base + "/window", {"handle": handle})
            request(base + "/window/maximize", {})
            time.sleep(1)
            state = snapshot()
        if state["ready"] and not state["hidden"]:
            if args.start_via_script:
                request(base + "/execute/sync", {"script": "document.getElementById('start').click();", "args": []})
            else:
                element = request(base + "/element", {"using": "css selector", "value": "#start"})
                key = element["element-6066-11e4-a52e-4f735466cecf"]
                request(base + "/element/" + key + "/click", {})
            observation_start = time.monotonic()
            while time.monotonic() - observation_start < args.observe_seconds:
                time.sleep(1)
                state = snapshot()
                if fatal(state):
                    break
                if time.monotonic() - observation_start >= 3 and "Starting with data/CD root" not in state["log"]:
                    break
        state["automationStart"] = "DOM diagnostic" if args.start_via_script else "native WebDriver click"
        output.with_suffix(".log").write_text(state["log"] + "\n")
        output.with_suffix(".json").write_text(json.dumps(state, indent=2) + "\n")
        output.with_suffix(".png").write_bytes(base64.b64decode(request(base + "/screenshot")))
        print("Safari build:", state["build"])
        print("Document focus at snapshot:", state["focused"])
        print("Start method:", "DOM diagnostic; input/audio activation unvalidated" if args.start_via_script else "native WebDriver click")
        print("Evidence:", output)
        for line in state["log"].splitlines():
            if any(token in line for token in ("[graphics]", "Assertion failed", "[build]", "[messagebox]")):
                print(line)
        context_passed = (build_id in state["build"]
                          and "SDL_GL_CreateContext success=1" in state["log"]
                          and "emscripten_webgl_commit_frame success=1" in state["log"])
        started = "Starting with data/CD root" in state["log"]
        visible_samples = all(s["visibility"] == "visible" for s in state["performance"] if s["phase"] != "startup")
        passed = started and context_passed and not fatal(state) and visible_samples
        print("All game performance samples visible:", visible_samples)
        print("Start handler executed:", "YES" if started else "NO; native WebDriver click did not start the game")
        print("Context creation/presentation calls:", "PASS" if context_passed else "NOT VALIDATED / FAILED")
        print("Engine remained alive during startup observation:", "YES" if passed else "NO / NOT VALIDATED")
        print("Inspect the screenshot for actual visuals; menu interaction and a full race are separate checks.")
        return 0 if passed else 1
    finally:
        if not args.session:
            request(base, method="DELETE")


if __name__ == "__main__":
    raise SystemExit(main())
