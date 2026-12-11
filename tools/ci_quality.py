#!/usr/bin/env python3
"""Quality gates: explicit limitations, no security or runtime certification."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent
MEDIA = {".png", ".jpg", ".jpeg", ".gif", ".bmp", ".webp"}
TEXT = {".c", ".h", ".cc", ".cpp", ".py", ".sh", ".yml", ".yaml",
        ".toml", ".ini", ".cfg", ".json", ".env"}
CODE = {".c", ".h", ".cc", ".cpp", ".py", ".sh", ".yml", ".yaml", ".toml"}
MEDIA_MAX = 64 * 1024 * 1024
TEXT_MAX = 2 * 1024 * 1024
INDICATORS = (
    ("github_token", re.compile(rb"(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{40,})")),
    ("cloud_key", re.compile(rb"\b(?:AKIA|ASIA)[A-Z0-9]{16}\b")),
    ("slack_token", re.compile(rb"xox[baprs]-[A-Za-z0-9-]{25,}")),
    ("openai_key", re.compile(rb"sk-(?:proj-)?[A-Za-z0-9_-]{35,}")),
    ("private_key", re.compile(rb"-----BEGIN (?:RSA |EC |OPENSSH |DSA )?PRIVATE KEY-----")),
    ("inline_secret", re.compile(
        rb"""(?i)\b(?:password|passwd|api_key|api-key|secret_key|client_secret)\s*[:=]\s*['"][A-Za-z0-9/+_=-]{20,}['"]""")),
)

def git(*args):
    p = subprocess.run(["git", *args], cwd=ROOT, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, check=False)
    if p.returncode:
        raise RuntimeError("git history unavailable or invalid")
    return p.stdout

def private_filename(path):
    return path.name.lower() in {".env", ".env.local", ".env.production",
                                  "id_rsa", "id_ed25519", "credentials.json", "secrets.json"}

def secret_rules(data):
    return [rule for rule, pattern in INDICATORS if pattern.search(data)]

def added_lines(diff):
    return "\n".join(line[1:] for line in diff.splitlines()
                     if line.startswith("+") and not line.startswith("+++"))

def reviewed(diff, commit=None):
    added = added_lines(diff)
    heading = re.search(r"(?m)^### Revisao incremental\b", added) is not None
    # Historical formatting correction only: the original commit already
    # contains all three audit criteria. No exception for absent reviews.
    if commit == "37d662355a1d3140c3d4e5c36fc4afbf4052c34c":
        heading = heading or "## V2.6c.1 — LCD GBC e quarta variante DMG" in added.splitlines()
    return heading and all(s in added for s in ("AUD-PERF", "AUD-PRIV", "AUD-GATE"))

def review_required(paths):
    return any(Path(p).suffix.lower() in CODE
               or p.startswith(".github/workflows/")
               or p.startswith(".github/scripts/") for p in paths)

def review_chain(branch, baseline, errors):
    active = os.environ.get("GITHUB_HEAD_REF") or os.environ.get("GITHUB_REF_NAME", "")
    if active != branch:
        return "other_branch"
    git("cat-file", "-e", baseline + "^{commit}")
    if subprocess.run(["git", "merge-base", "--is-ancestor", baseline, "HEAD"],
                      cwd=ROOT, check=False).returncode:
        errors.append("AUD-GATE: baseline not ancestor of HEAD")
        return "failed"
    integrated = branch in {"integration/backend-visual", "integration/backend-visual-complete", "feature/multiplayer"}
    mode = "--first-parent" if integrated else "--no-merges"
    commits = git("rev-list", "--reverse", mode, baseline + "..HEAD").decode().splitlines()
    for commit in commits:
        changed = git("diff", "--name-only", commit+"^1", commit).decode(errors="replace").splitlines()
        if not review_required(changed):
            continue
        if "docs/AUDITORIA_SEGURANCA.md" not in changed:
            errors.append("AUD-GATE: missing same-commit review " + commit[:12])
            continue
        patch = git("diff", "--unified=0", commit+"^1", commit, "--",
                    "docs/AUDITORIA_SEGURANCA.md").decode(errors="replace")
        if not reviewed(patch, commit):
            errors.append("AUD-GATE: incomplete audit markers in " + commit[:12])
    return "checked_" + str(len(commits)) + "_commits"

def runtime_budget(value, approved_limit):
    if approved_limit is None:
        return "baseline_pending"
    if value is None:
        return "measurement_missing"
    return "passed" if value <= approved_limit else "exceeded"

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--branch", required=True)
    p.add_argument("--baseline", required=True)
    args = p.parse_args()
    errors = []
    totals = dict(media_files=0, media_bytes=0, biggest_media_bytes=0,
                  inspected_source_files=0)
    for raw in git("ls-files", "-z").split(b"\0"):
        if not raw:
            continue
        rel = Path(os.fsdecode(raw))
        file = ROOT / rel
        if not file.is_file() or file.is_symlink():
            continue
        size = file.stat().st_size
        if private_filename(rel):
            errors.append("AUD-PRIV: tracked private filename: " + str(rel))
        if rel.suffix.lower() in MEDIA:
            totals["media_files"] += 1
            totals["media_bytes"] += size
            totals["biggest_media_bytes"] = max(totals["biggest_media_bytes"], size)
            if size > MEDIA_MAX:
                errors.append("AUD-PERF: single asset over 64 MiB: " + str(rel))
        if rel.suffix.lower() not in TEXT:
            continue
        totals["inspected_source_files"] += 1
        if size > TEXT_MAX:
            errors.append("AUD-PRIV: source exceeds scan limit: " + str(rel))
            continue
        data = file.read_bytes()
        if b"\0" in data:
            errors.append("AUD-PRIV: binary content in tracked text: " + str(rel))
            continue
        for rule in secret_rules(data):
            errors.append("AUD-PRIV: " + rule + " in " + str(rel))

    commits = review_chain(args.branch, args.baseline, errors)
    report = {
        "branch": args.branch,
        "commit": os.environ.get("GITHUB_SHA", "local"),
        "AUD-GATE": {"commit_review": commits, "blockers": len(errors)},
        "AUD-PRIV": {"static_secret_indicators": "failed" if any(
            x.startswith("AUD-PRIV") for x in errors) else "passed",
            "runtime_dataflow_logs_network": "manual_review_pending"},
        "AUD-PERF": {"asset_limit": "failed" if any(
            x.startswith("AUD-PERF") for x in errors) else "passed",
            "source_snapshot": totals, "fps": "not_measured",
            "peak_ram": "not_measured", "startup_time": "not_measured",
            "runtime_baselines": "pending"},
        "distribution": "development_only", "errors": errors}
    (ROOT / "QUALITY-REPORT.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    for error in errors:
        print("::error::" + error, file=sys.stderr)
    print("AUD-PERF: static asset limits passed only if no findings; runtime pending")
    print("AUD-PRIV: heuristic source scan only; dataflow review pending")
    print("AUD-GATE:", commits, "; blockers:", len(errors))
    return int(bool(errors))

if __name__ == "__main__":
    sys.exit(main())
