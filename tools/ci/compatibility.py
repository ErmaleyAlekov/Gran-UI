"""П.3/П.4: запуск из корня Gran / Run from the Gran project root."""
import argparse
import re
import subprocess
import tempfile
from pathlib import Path
from xml.etree import ElementTree as ET

from compat_abi import check_abi
from compat_corpus import SCHEMA, validate_corpus
from compat_schema import compare


def previous_minor_tag(before=None):
    tags = subprocess.check_output(["git", "tag", "--merged", "HEAD", "--sort=-v:refname"], text=True)
    for tag in tags.splitlines():
        match = re.fullmatch(r"v(\d+)\.(\d+)\.0", tag)
        if match and (before is None or tuple(map(int, match.groups())) < before):
            return tag
    raise ValueError("No reachable release baseline; fetch the release tags and history")


def header_version():
    header = Path("include/gran/gran_version.h").read_text(encoding="utf-8")
    parts = dict(re.findall(r"^#define GRAN_VERSION_(MAJOR|MINOR|PATCH) (\d+)$", header, re.MULTILINE))
    return tuple(int(parts[key]) for key in ("MAJOR", "MINOR", "PATCH"))


def baseline(branch):
    if not branch:
        raise ValueError("Missing target branch")
    release = re.fullmatch(r"release/(\d+)\.(\d+)", branch)
    if release:
        tag = f"v{release[1]}.{release[2]}.0"
        found = subprocess.run(["git", "show-ref", "--verify", "--quiet", f"refs/tags/{tag}"], check=False)
        if found.returncode != 1:
            found.check_returncode()
            return tag, True
        # До первого тега ветка выпуска сохраняет совместимость с прошлой минорной версией.
        # Before its first tag, the release branch keeps compatibility with the previous minor version.
        target = tuple(map(int, release.groups()))
        if header_version() != (*target, 0):
            raise ValueError(f"Missing required release baseline {tag}; fetch the release tags and history")
        previous = previous_minor_tag(before=target)
        if target[1] > 0 and previous != f"v{target[0]}.{target[1] - 1}.0":
            raise ValueError(f"Missing reachable release baseline v{target[0]}.{target[1] - 1}.0; "
                             "fetch the release tags and history")
        return previous, False
    if branch.startswith("release/"):
        raise ValueError(f"Unknown release branch: {branch}")
    return previous_minor_tag(), False


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--branch", required=True)
    parser.add_argument("--library", required=True, type=Path)
    parser.add_argument("--beresta", required=True, type=Path)
    args = parser.parse_args()
    tag, strict = baseline(args.branch)
    print(f"Compatibility: {args.branch} / {tag}", flush=True)
    previous = subprocess.check_output(["git", "show", f"{tag}:{SCHEMA}"])
    compare(ET.fromstring(previous), ET.parse(SCHEMA).getroot(), strict, tag == "v0.2.0" and not strict,
            webview_transition=tag == "v0.3.0")
    overlay = "schemas/gran-overlay.xsd"
    if subprocess.check_output(["git", "ls-tree", "--name-only", tag, "--", overlay]).strip():
        tagged = subprocess.check_output(["git", "show", f"{tag}:{overlay}"])
        compare(ET.fromstring(tagged), ET.parse(overlay).getroot(), strict, False, path="overlay")
        print(f"{tag}: overlay schema compatible", flush=True)
    with tempfile.TemporaryDirectory() as temporary:
        directory = Path(temporary)
        check_abi(tag, strict, args.library, directory)
        validate_corpus(tag, directory, args.beresta)


if __name__ == "__main__":
    main()
