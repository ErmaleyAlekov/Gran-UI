"""Compare compiler diagnostics for two configured Ninja builds."""
import argparse
from difflib import SequenceMatcher
from functools import lru_cache
import json
import os
from pathlib import Path
import re
import subprocess


def output(args, cwd):
    return subprocess.check_output(args, cwd=cwd, text=True, encoding="utf-8", errors="replace")


def dependent_objects(root, build, changed):
    tracked = {root / name for name in changed}
    dependencies = set()
    target = None
    with subprocess.Popen(["ninja", "-t", "deps"], cwd=build, stdout=subprocess.PIPE,
                          text=True, encoding="utf-8", errors="replace") as ninja:
        for line in ninja.stdout:
            if ": #deps " in line:
                target = line.split(": #deps ", 1)[0]
            elif target and line.startswith("    "):
                path = Path(os.path.normpath(build / line.strip()))
                if path in tracked:
                    dependencies.add((build / target).resolve())
                    target = None
        if ninja.wait():
            raise SystemExit("Cannot read Ninja header dependencies")
    return dependencies


def selected_entries(root, build, changed):
    entries = json.loads((build / "compile_commands.json").read_text(encoding="utf-8"))
    dependencies = set()
    if changed and any(Path(name).suffix in (".h", ".hpp", ".inl") for name in changed):
        dependencies = dependent_objects(root, build, changed)
    selected = []
    for entry in entries:
        directory = Path(entry["directory"])
        source = (directory / entry["file"]).resolve()
        if not source.is_relative_to(root) or source.suffix not in (".cpp", ".c", ".cc"):
            continue
        name = source.relative_to(root)
        if name.parts[0] not in ("src", "tests", "examples", "tools"):
            continue
        obj = (directory / entry["output"]).resolve()
        if changed is None or name.as_posix() in changed or obj in dependencies:
            selected.append(entry)
    return selected


WARNING = re.compile(r"^(.+?):(\d+):\d+: (?:warning|error|style|performance|portability): (.+)$")
MS_WARNING = re.compile(r"^(.+?)\((\d+)(?:,\d+)?\)\s*:\s*warning (C\d+: .+)$")


def collect(command, cwd, root, findings):
    run = subprocess.run(command, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         text=True, encoding="utf-8", errors="replace")
    if run.returncode:
        raise SystemExit(run.stdout[-8000:] or f"Analyzer exited with status {run.returncode}")
    for line in run.stdout.splitlines():
        match = WARNING.match(line) or MS_WARNING.match(line)
        if match:
            path = (cwd / match[1]).resolve()
            if path.is_relative_to(root):
                message = match[3].replace(str(root), ".").replace(root.as_posix(), ".")
                findings.add((path.relative_to(root).as_posix(), int(match[2]), message))


def analyze(tool, root, build, entries):
    print(f"{root.name}: {tool} checks {len(entries)} translation units", flush=True)
    findings = set()
    if tool == "cppcheck" and entries:
        database = build / "analysis-commands.json"
        database.write_text(json.dumps(entries), encoding="utf-8")
        collect(["cppcheck", "--quiet", "--enable=warning,performance,portability",
                 "--template={file}:{line}:{column}: {severity}: {message} [{id}]",
                 "--project=" + str(database)], build, root, findings)
    else:
        for entry in entries:
            if tool == "msvc":
                command = entry["command"] + " /analyze:only /analyze:external- /analyze:autolog-"
            else:
                command = [os.environ.get("CLANG_TIDY", "clang-tidy"), "-p", str(build), entry["file"]]
            collect(command, Path(entry["directory"]), root, findings)
    return findings


@lru_cache(maxsize=128)
def matching_lines(before, after):
    if not before.is_file() or not after.is_file():
        return {}
    old = before.read_bytes().splitlines()
    new = after.read_bytes().splitlines()
    if old == new:
        return {i: i for i in range(1, len(old) + 1)}
    return {a + i + 1: b + i + 1 for a, b, count in SequenceMatcher(None, old, new).get_matching_blocks()
            for i in range(count)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tool", choices=["clang-tidy", "cppcheck", "msvc"])
    for name in ("base", "base_build", "head", "head_build"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--full", action="store_true")
    args = parser.parse_args()
    base, head = args.base.resolve(), args.head.resolve()
    base_build, head_build = args.base_build.resolve(), args.head_build.resolve()
    commit = output(["git", "rev-parse", "HEAD"], base).strip()
    renamed = output(["git", "diff", "-M", "--diff-filter=R", "--name-status", "-z", commit, "HEAD"], head).split("\0")
    renames = dict(zip(renamed[1::3], renamed[2::3]))
    changed = None
    report_paths = None
    if not args.full:
        changed = set(output(["git", "diff", "--no-renames", "--name-only", "-z", commit, "HEAD"], head).split("\0"))
        report_paths = changed
        selected = set()
        for tree, build in ((base, base_build), (head, head_build)):
            for entry in selected_entries(tree, build, changed):
                selected.add(Path(entry["file"]).relative_to(tree).as_posix())
        changed = selected
    old = analyze(args.tool, base, base_build, selected_entries(base, base_build, changed))
    new = analyze(args.tool, head, head_build, selected_entries(head, head_build, changed))
    if report_paths is not None:
        new = {finding for finding in new if finding[0] in report_paths}
    known = set()
    for path, line, message in old:
        target = renames.get(path, path)
        mapped = matching_lines(base / path, head / target).get(line)
        if mapped is not None:
            known.add((target, mapped, message))
    failures = len(new - known)
    for path, line, message in sorted(new - known):
        print(f"{path}:{line}: {message}")
    print(f"{len(new)} diagnostics, {failures} new")
    raise SystemExit(bool(failures))


if __name__ == "__main__":
    main()
