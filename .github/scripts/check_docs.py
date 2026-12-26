"""Validate optional engineering document metadata and archive immutability."""
import argparse
import datetime
import re
import subprocess
import sys
from pathlib import Path

TAGS = set("HND MNG STS SCP CHG DES EXP BLD TST CI SEC USR REL".split())
META = re.compile(
    r"^Tags:\s*(.*?)\s*\|\s*Owner:\s*`?([^`|]+?)`?\s*\|\s*Updated:\s*(\d{4}-\d{2}-\d{2})\s*$",
    re.MULTILINE,
)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--base", help="PR base commit; check existing history files")
    args = parser.parse_args()
    errors = []
    for path in sorted(Path("docs").rglob("*.md")):
        if "history" in path.parts:
            continue
        text = path.read_text(encoding="utf-8")
        # Metadata is recommended, not mandatory for every document.
        if not re.search(r"^Tags:", text[:1000], re.MULTILINE):
            continue
        match = META.search(text[:1000])
        if not match:
            errors.append(f"{path}: invalid metadata format")
            continue
        tags = [tag.strip() for tag in match.group(1).split(",")]
        if not tags or any(tag not in TAGS for tag in tags):
            errors.append(f"{path}: unknown tags: {tags}")
        try:
            datetime.date.fromisoformat(match.group(3))
        except ValueError:
            errors.append(f"{path}: invalid date")
        owner = match.group(2).strip()
        if owner != path.as_posix():
            errors.append(f"{path}: Owner must be its repository-relative path, got {owner}")
    if args.base:
        # Disable rename detection so moving an archive is also detected as deletion.
        result = subprocess.run(
            ["git", "diff", "--no-renames", "--name-status", "--diff-filter=MDT",
             f"{args.base}...HEAD", "--", "docs/development/history/"],
            check=True, capture_output=True, text=True,
        )
        for line in result.stdout.splitlines():
            status, _, path = line.partition("\t")
            # The archive index is maintained as new snapshots are added.
            if path != "docs/development/history/README.md":
                errors.append(f"immutable history changed ({status}): {path}")
    if errors:
        print("\n".join(errors), file=sys.stderr)
        return 1
    print("Document metadata and archive checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
