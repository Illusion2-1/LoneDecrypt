"""Exercise release selection against real Git histories and Actions events."""

import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

SCRIPT = Path(__file__).resolve().parents[1] / ".github/scripts/release-version.py"


@unittest.skipUnless(shutil.which("git"), "Git is required for release workflow tests")
class ReleaseVersionTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.git("init", "-q")
        self.git("config", "user.name", "Release test")
        self.git("config", "user.email", "release-test@example.invalid")
        self.before = self.commit("0.1.0")

    def git(self, *args):
        return subprocess.check_output(["git", *args], cwd=self.root, text=True).strip()

    def commit(self, version):
        path = self.root / "VERSION"
        if version is None:
            path.unlink(missing_ok=True)
        else:
            path.write_text(version + "\n", encoding="utf-8")
        self.git("add", "-A")
        self.git("commit", "-qm", "test", "--allow-empty")
        return self.git("rev-parse", "HEAD")

    def detect(self, event_name="push", ref="refs/heads/main", before=None, deleted=False):
        event_path = self.root / "event.json"
        event_path.write_text(json.dumps({
            "repository": {"default_branch": "main"}, "ref": ref,
            "before": before or self.before, "deleted": deleted,
        }), encoding="utf-8")
        output_path = self.root / "output"
        output_path.write_text("", encoding="utf-8")
        result = subprocess.run([sys.executable, str(SCRIPT)], cwd=self.root, text=True,
                                capture_output=True, env=dict(os.environ,
            GITHUB_EVENT_NAME=event_name, GITHUB_EVENT_PATH=str(event_path),
            GITHUB_SHA=self.git("rev-parse", "HEAD"), GITHUB_OUTPUT=str(output_path)))
        return result, output_path.read_text(encoding="utf-8")

    def assert_selection(self, version="", **kwargs):
        result, output = self.detect(**kwargs)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(output, f"publish={str(bool(version)).lower()}\nversion={version}\n")

    def test_unchanged_or_whitespace_only_does_not_publish(self):
        self.assert_selection()
        self.commit(" 0.1.0 \n")
        self.assert_selection()

    def test_version_increases_are_compared_numerically(self):
        for version in ("0.1.1", "0.10.0", "1.0.0"):
            with self.subTest(version=version):
                self.commit(version)
                self.assert_selection(version)

    def test_non_release_events_do_not_publish(self):
        self.commit("0.2.0")
        for kwargs in ({"event_name": "pull_request"}, {"event_name": "workflow_dispatch"},
                       {"ref": "refs/heads/feature"}, {"ref": "refs/tags/0.2.0"}, {"deleted": True}):
            with self.subTest(kwargs=kwargs):
                self.assert_selection(**kwargs)

    def test_initial_push_and_first_nonempty_version(self):
        self.assert_selection("0.1.0", before="0" * 40)
        for previous in (None, ""):
            with self.subTest(previous=previous):
                before = self.commit(previous)
                self.commit("0.1.0")
                self.assert_selection("0.1.0", before=before)

    def test_multiple_commits_use_push_base(self):
        self.commit("0.2.0")
        self.commit("0.2.0")  # An unrelated commit follows the bump in the same push.
        self.assert_selection("0.2.0")

    def test_downgrade_deleted_and_invalid_versions_fail(self):
        for version in ("0.0.9", None, "", "v0.2.0", "0.02.0", "0.2.0-rc.1", "0.2.0\nextra"):
            with self.subTest(version=version):
                self.commit(version)
                result, output = self.detect()
                self.assertNotEqual(result.returncode, 0)
                self.assertEqual(output, "")

    def test_missing_push_base_fails_closed(self):
        self.commit("0.2.0")
        result, output = self.detect(before="f" * 40)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(output, "")

    def test_conflicting_tag_is_rejected(self):
        self.git("tag", "0.2.0")
        self.commit("0.2.0")
        result, output = self.detect()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("already points to a different commit", result.stderr)
        self.assertEqual(output, "")

    def test_matching_tag_allows_retry(self):
        self.commit("0.2.0")
        self.git("tag", "-a", "0.2.0", "-m", "Release")
        self.assert_selection("0.2.0")


if __name__ == "__main__":
    unittest.main()
