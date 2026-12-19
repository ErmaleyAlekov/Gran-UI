"""Summarize the memory experiment. All byte counts come from the target PID."""
import argparse
import csv
import json
from pathlib import Path
from statistics import median

def page_groups(path):
    result = {}
    with path.open(encoding="utf-8-sig") as source:
        for key, committed, private_ws, shareable_ws in csv.reader(source):
            if key == "PRIVATE_BYTES":
                result["private_bytes"] = int(committed)
                continue
            kind, _, image = key.partition(":")
            name = image.lower()
            group = kind.lower()
            if kind == "IMAGE":
                if name.startswith(("amd", "ati")):
                    group = "amd_image"
                elif name in {"d3d12.dll", "d3d12core.dll", "dxgi.dll", "dxcore.dll", "dxil.dll"}:
                    group = "directx_image"
                elif name in {"gran.exe", "minid3d12.exe"}:
                    group = "app_image"
                else:
                    group = "other_image"
            for suffix, value in zip(("commit", "private_ws", "shareable_ws"),
                                     (committed, private_ws, shareable_ws)):
                field = f"{group}_{suffix}"
                result[field] = result.get(field, 0) + int(value)
    return result

def observation(root, case, round_no):
    prefix = root / f"{round_no}-{case}"
    item = {"round": round_no, "case": case}
    item.update(page_groups(prefix.with_suffix(".pages.csv")))
    with prefix.with_suffix(".gpu.csv").open(encoding="utf-8-sig") as source:
        for counter in csv.DictReader(source):
            for key in ("DedicatedUsage", "SharedUsage", "TotalCommitted"):
                item[key] = item.get(key, 0) + int(counter[key])
    if case == "native":
        with prefix.with_suffix(".stdout").open(encoding="utf-8-sig") as source:
            for name, value in csv.reader(source):
                item[f"stage_{name}"] = int(value)
    return item

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    files = sorted(args.directory.glob("*-native.pages.csv"))
    rounds = sorted(int(file.name.split("-")[0]) for file in files)
    observations = [observation(args.directory, case, index)
                    for index in rounds for case in ("native", "empty", "form")]
    with args.output.open("x", encoding="utf-8") as dest:
        for row in observations:
            print(json.dumps(row, separators=(",", ":")), file=dest)
    for case in ("native", "empty", "form"):
        rows = [row for row in observations if row["case"] == case and row["round"] > 0]
        fields = sorted(set.union(*(set(row) for row in rows)) - {"round", "case"})
        print(case, {key: round(median(row.get(key, 0) for row in rows)/2**20, 3)
                     for key in fields})

if __name__ == "__main__":
    main()
