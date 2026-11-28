"""Emit release outputs only for a VERSION increase pushed to the default branch."""

import json
import os
from pathlib import Path
import re
import subprocess


def git(*args):
    return subprocess.check_output(["git", *args], text=True).strip()


def version_at(commit):
    # Distinguish an absent VERSION from an unavailable push base (fail closed).
    if not git("ls-tree", "--name-only", commit, "--", "VERSION"):
        return ""
    return git("show", f"{commit}:VERSION")


def parse_version(value):
    if not re.fullmatch(r"(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)", value):
        raise ValueError("VERSION must contain a version in MAJOR.MINOR.PATCH format")
    return tuple(map(int, value.split(".")))


def release_version(event_name, event, sha):
    if (event_name != "push" or event.get("deleted")
            or event.get("ref") != f"refs/heads/{event['repository']['default_branch']}"):
        return ""

    current = version_at(sha)
    current_parts = parse_version(current)
    before = event["before"]
    previous = "" if before == "0" * 40 else version_at(before)
    if previous:
        previous_parts = parse_version(previous)
        if current_parts == previous_parts:
            return ""
        if current_parts < previous_parts:
            raise ValueError("VERSION must increase; refusing to publish a downgrade")

    tag = f"refs/tags/{current}"
    if git("tag", "--list", current) and git("rev-parse", f"{tag}^{{commit}}") != sha:
        raise ValueError(f"Tag {current} already points to a different commit")
    return current


if __name__ == "__main__":
    try:
        event = json.loads(Path(os.environ["GITHUB_EVENT_PATH"]).read_text(encoding="utf-8"))
        version = release_version(os.environ["GITHUB_EVENT_NAME"], event, os.environ["GITHUB_SHA"])
    except (ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error)) from None
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as output:
        output.write(f"publish={str(bool(version)).lower()}\nversion={version}\n")
