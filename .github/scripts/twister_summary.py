#!/usr/bin/env python3
"""Print a Markdown summary of a twister.json report."""
import collections
import json
import pathlib
import sys


def main():
    report = pathlib.Path(sys.argv[1])
    if not report.is_file():
        print("No Twister report was produced. Check the build log.")
        return

    suites = json.loads(report.read_text()).get("testsuites", [])
    counts = collections.Counter(s.get("status", "unknown") for s in suites)

    print("## Twister results")
    print(", ".join(f"**{n}** {status}" for status, n in sorted(counts.items())))

    problems = [s for s in suites if s.get("status") in ("failed", "error")]
    if problems:
        print("\n| Suite | Platform | Status | Reason |\n| --- | --- | --- | --- |")
        for s in problems:
            reason = str(s.get("reason", "")).replace("|", "\\|").replace("\n", " ")
            print(f"| {s.get('name')} | {s.get('platform')} | {s['status']} | {reason} |")


if __name__ == "__main__":
    main()
