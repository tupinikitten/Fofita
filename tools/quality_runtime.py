#!/usr/bin/env python3
"""Process probe for development CI. Synthetic-profile log leakage and timings only."""
import argparse
import json
import os
from pathlib import Path
import platform
import secrets
import statistics
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parent.parent


def leaked(output, canary, fake_profile):
    """Never include the secret/canary bytes in findings or printed logs."""
    return canary.encode() in output or os.fsencode(str(fake_profile)) in output


def run_probe(command, repeat=1, timeout=120, cwd=ROOT):
    if not command:
        raise ValueError("command required")
    if not 1 <= repeat <= 10 or not 1 <= timeout <= 1800:
        raise ValueError("invalid probe parameters")
    timings = []
    failure = None
    with tempfile.TemporaryDirectory(prefix="fofita-ci-probe-") as dirname:
        canary = "FOFITA_SYNTHETIC_" + secrets.token_hex(12)
        profile = Path(dirname) / canary
        profile.mkdir(mode=0o700)
        env = os.environ.copy()
        for name in ("HOME", "USERPROFILE", "APPDATA", "LOCALAPPDATA",
                     "XDG_CONFIG_HOME", "XDG_DATA_HOME"):
            env[name] = str(profile)
        env["FOFITA_PRIVACY_PROBE"] = canary
        for attempt in range(repeat):
            start = time.perf_counter()
            try:
                result = subprocess.run(command, cwd=cwd, env=env,
                                        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                        timeout=timeout, check=False)
            except subprocess.TimeoutExpired as exc:
                failure = "timeout"
                break
            elapsed = (time.perf_counter() - start) * 1000
            timings.append(round(elapsed, 3))
            if leaked(result.stdout + result.stderr, canary, profile):
                failure = "synthetic_profile_exposed_in_stdout_or_stderr"
                break
            if result.returncode:
                failure = "subprocess_nonzero_exit"
                break
    return {
        "status": "failed" if failure else "passed",
        "failure_rule": failure,
        "executions": len(timings),
        "wall_ms_samples": timings,
        "wall_ms_median": round(statistics.median(timings), 3) if timings else None,
        "platform": platform.system(),
        "synthetic_profile_log_check": "failed" if failure ==
            "synthetic_profile_exposed_in_stdout_or_stderr" else "passed",
        "scope": "executed_command_stdout_stderr_only",
        "peak_ram": "not_measured",
        "fps": "not_measured",
        "baseline": "pending_hardware_measurement",
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--label", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--repeat", type=int, default=1)
    parser.add_argument("--timeout", type=int, default=120)
    parser.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    command = args.command[1:] if args.command[:1] == ["--"] else args.command
    if not command:
        parser.error("provide a command after --")
    report = run_probe(command, repeat=args.repeat, timeout=args.timeout)
    report["label"] = args.label
    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n",
                      encoding="utf-8")
    print("Dynamic privacy probe:", args.label, report["status"],
          "executions:", report["executions"],
          "median_ms:", report["wall_ms_median"],
          "runtime FPS/RAM: not measured")
    if report["failure_rule"]:
        print("::error::Dynamic quality probe failure: " + report["failure_rule"],
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
