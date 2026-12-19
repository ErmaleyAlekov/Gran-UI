"""Compare compact-form benchmark medians against the original C.5 observations."""
import argparse
import json
import sys
from decimal import Decimal
from pathlib import Path
from statistics import median

METRICS = {"startupMs": "ms", "privateBytes": "B", "frameMs": "ms", "payloadBytes": "B"}
GEOMETRY = ("clientWidth", "clientHeight", "dpi")
CASES = ("Gran", "Widgets", "Quick", "Electron", "Wpf")


def read_rounds(path, names):
    groups = {name: {} for name in names}
    with path.open(encoding="utf-8-sig") as source:
        for number, line in enumerate(source, 1):
            row = json.loads(line, parse_float=Decimal, parse_int=Decimal)
            name = row["name"]
            if name not in groups:
                continue
            index = row["round"]
            if type(index) is not Decimal or index not in range(6) or index in groups[name]:
                raise ValueError(f"{path}:{number}: invalid or duplicate round {index} for {name}")
            for field in (*METRICS, *GEOMETRY):
                value = row[field]
                if type(value) is not Decimal or not value.is_finite() or value <= 0:
                    raise ValueError(f"{path}:{number}: invalid {field}")
            groups[name][index] = row
    for name, rounds in groups.items():
        if set(rounds) != set(range(6)):
            raise ValueError(f"{path}: {name} requires warm-up 0 and measured rounds 1–5")
    return groups


def compare(reference, observed):
    results = []
    for name, rounds in reference.items():
        for field in GEOMETRY:
            values = {rounds[i][field] for i in rounds} | {r[field] for r in observed[name].values()}
            if len(values) != 1:
                raise ValueError(f"{name}: incompatible {field}: {sorted(values)}")
        for metric, unit in METRICS.items():
            baseline = median(rounds[i][metric] for i in range(1, 6))
            current = median(observed[name][i][metric] for i in range(1, 6))
            exceeded = current * 10 > baseline * 11
            change = (current / baseline - 1) * 100
            results.append((name, metric, unit, baseline, current, change, exceeded))
    return results


def report(results, explanations):
    valid_keys = {f"{name}.{metric}" for name, metric, *_ in results}
    if not isinstance(explanations, dict) or set(explanations) - valid_keys:
        raise ValueError("Explanations must be keyed by a selected application and metric")
    if any(not isinstance(text, str) or not text.strip() for text in explanations.values()):
        raise ValueError("Each explanation must contain a reason")
    lines = ["| Application | Metric | C.5 | Current | Change | Result |",
             "|---|---|---:|---:|---:|---|"]
    failed = False
    for name, metric, unit, base, current, change, exceeded in results:
        reason = explanations.get(f"{name}.{metric}", "")
        status = "pass"
        if exceeded:
            status = "explained" if reason else "REGRESSION"
            failed |= not bool(reason)
        lines.append(f"| {name} | {metric} ({unit}) | {base:f} | {current:f} | {change:+.2f}% | {status} |")
    for key, reason in explanations.items():
        lines.append(f"\n{key}: {reason.strip()}")
    return "\n".join(lines), int(failed)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--cases", choices=CASES, nargs="+", required=True)
    parser.add_argument("--explanations", default="{}", help='Per-run JSON, e.g. {"Gran.payloadBytes":"reason"}')
    parser.add_argument("--summary", type=Path)
    args = parser.parse_args()
    reference = read_rounds(args.baseline, args.cases)
    observed = read_rounds(args.candidate, args.cases)
    message, code = report(compare(reference, observed), json.loads(args.explanations or "{}"))
    print(message)
    if args.summary:
        with args.summary.open("a", encoding="utf-8") as output:
            print(message, file=output)
    return code


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ValueError, OSError, KeyError, TypeError, ArithmeticError) as error:
        print(f"Invalid benchmark input: {error}", file=sys.stderr)
        sys.exit(2)
