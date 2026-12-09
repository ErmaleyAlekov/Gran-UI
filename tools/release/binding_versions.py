"""Synchronize source-distributed binding metadata with gran_version.h."""
import argparse
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]


def version_fields():
    header = (ROOT / "include/gran/gran_version.h").read_text(encoding="utf-8")
    fields = dict(re.findall(r"^#define GRAN_(\w+) (\d+|\"[^\"]*\")$", header, re.MULTILINE))
    number = ".".join(fields["VERSION_" + key] for key in ("MAJOR", "MINOR", "PATCH"))
    return number, number + fields["VERSION_PRERELEASE"].strip('"'), fields["ABI_VERSION"]


def synchronize(check):
    number, version, abi = version_fields()
    bindings = ROOT / "bindings"
    updates = {
        "python/granui.py": [(r'(__version__ = )"[^"]+"', f'"{version}"'), (r"(_ABI_VERSION = )\d+", abi)],
        "csharp/GranUI.csproj": [(r"(<Version>)[^<]+", version), (r"(<AssemblyVersion>)[^<]+", number + ".0")],
        "csharp/GranUI.cs": [(r"(const uint expectedAbi = )\d+", abi)],
        "java/src/granui/Application.java": [
            (r'(String BINDING_VERSION = )"[^"]+"', f'"{version}"'), (r"(int EXPECTED_ABI = )\d+", abi)],
        "java/MANIFEST.MF": [(r"(Implementation-Version: )[^\r\n]+", version)],
    }
    for name, substitutions in updates.items():
        path = bindings / name
        original = path.read_bytes().decode("utf-8")
        updated = original
        for pattern, value in substitutions:
            updated, count = re.subn(pattern, lambda m: m[1] + value, updated)
            if count != 1:
                raise SystemExit(f"Expected one version field in {path}: {pattern}")
        if updated != original:
            if check:
                raise SystemExit(f"Stale binding metadata in {path}. Run tools/release/binding_versions.py")
            path.write_bytes(updated.encode("utf-8"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    synchronize(parser.parse_args().check)
