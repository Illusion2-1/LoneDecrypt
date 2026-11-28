"""Offline importer checks: preserve source precision without inventing UTC instants."""

import datetime as dt
import importlib.util
from pathlib import Path
import unittest
from zoneinfo import ZoneInfo, ZoneInfoNotFoundError

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("archive_import", ROOT / "tools/update_calendar_data.py")
archive = importlib.util.module_from_spec(spec)
spec.loader.exec_module(archive)


class ArchiveImportTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rows = [row for row in archive.read_csv(archive.CSV, archive.FIELDS)
                    if row[0].startswith("2022-")]

    @staticmethod
    def block(row, end_time="20:00", start_time=""):
        months = "Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec".split()

        def label(value):
            date = dt.date.fromisoformat(value)
            return f"{date.day}th {months[date.month - 1]} {date.year}"

        time_text = lambda value: f" ({value})" if value else ""
        codes = "".join(f'<div class="small font-weight-bold">{name}</div>'
                        f'<div>{" ".join(code[i:i + 2] for i in range(0, 8, 2))}</div>'
                        for name, code in zip(["Alpha", "Bravo", "Charlie"], row[2:]))
        return (f'<div class="nukecodes-archive-item"><span>{label(row[0])}{time_text(start_time)}</span>'
                f'<span>{label(row[1])}{time_text(end_time)}</span>{codes}</div>')

    def parse_with_first(self, **kwargs):
        raw = self.block(self.rows[0], **kwargs) + "".join(self.block(row) for row in self.rows[1:])
        return archive.import_html(raw.encode("utf-8"))

    def test_displayed_time_preserved_without_changing_dates(self):
        rows, times = self.parse_with_first(end_time="04:30")
        self.assertEqual(rows, self.rows)
        self.assertEqual(times[0], self.rows[0] + ("04:30",))
        self.assertTrue(all(row[:-1] in rows for row in times))

    def test_missing_time_stays_unknown(self):
        rows, times = self.parse_with_first(end_time="")
        self.assertEqual(rows, self.rows)
        self.assertEqual(times[0][-1], "")

    def test_invalid_or_new_time_formats_fail(self):
        for value in ["25:00", "12:60", "20:00 UTC", "8pm"]:
            with self.subTest(value=value), self.assertRaises(ValueError):
                self.parse_with_first(end_time=value)
        with self.assertRaises(ValueError):
            self.parse_with_first(start_time="10:00")

    def test_duplicate_publications_keep_their_individual_display_times(self):
        raw = "".join(self.block(row) for row in self.rows) + self.block(self.rows[0], end_time="14:49")
        rows, times = archive.import_html(raw.encode("utf-8"))
        self.assertEqual(len(rows), len(self.rows) + 1)
        self.assertEqual({row[-1] for row in times if row[:-1] == self.rows[0]}, {"14:49", "20:00"})
        with self.assertRaises(ValueError):
            archive.validate_display_times(rows, times[:-1])

    def test_archived_september_boundary_precision(self):
        rows = archive.read_csv(archive.CSV, archive.FIELDS)
        times = archive.read_csv(archive.DISPLAY_TIMES, archive.DISPLAY_FIELDS)
        archive.validate_display_times(rows, times)
        self.assertIn(("2025-09-15", "2025-09-22", "24040350", "48194248", "07822996", "20:00"), times)

    def test_normalization_preserves_end_day_and_bounds_unknown_start(self):
        row = ("2025-09-15", "2025-09-22", "24040350", "48194248", "07822996", "20:00")
        normalized = archive.normalize_display_times([row], dt.timezone(dt.timedelta(hours=-4)))
        self.assertEqual(normalized, [row[:5] + ("2025-09-16T04:00:00Z", "2025-09-23T00:00:00Z")])
        archive.validate_utc([row[:5]], normalized)
        with self.assertRaises(ValueError):
            archive.normalize_display_times([row[:-1] + ("",)], dt.timezone.utc)
        with self.assertRaises(ValueError):
            archive.validate_utc([row[:5]], [])

    def test_dst_and_ambiguous_local_times(self):
        try:
            zone = ZoneInfo("America/New_York")
        except ZoneInfoNotFoundError:
            self.skipTest("Explicit import requires IANA tzdata; normal offline builds do not")
        codes = ("00000001", "00000002", "00000003")
        spring = ("2025-03-03", "2025-03-10") + codes + ("20:00",)
        autumn = ("2025-10-27", "2025-11-03") + codes + ("19:00",)
        rows = archive.normalize_display_times([spring, autumn], zone)
        self.assertEqual(rows[0][5:], ("2025-03-04T05:00:00Z", "2025-03-11T00:00:00Z"))
        self.assertEqual(rows[1][5:], ("2025-10-28T04:00:00Z", "2025-11-04T00:00:00Z"))
        for start, end, clock in [("2025-03-02", "2025-03-09", "02:30"),
                                  ("2025-10-26", "2025-11-02", "01:30")]:
            with self.subTest(end=end), self.assertRaises(ValueError):
                archive.normalize_display_times([(start, end) + codes + (clock,)], zone)

    def test_normalized_snapshot_matches_verified_display_zone(self):
        try:
            zone = ZoneInfo("America/New_York")
        except ZoneInfoNotFoundError:
            self.skipTest("IANA tzdata not installed; hashes and generated data remain checked")
        display = archive.read_csv(archive.DISPLAY_TIMES, archive.DISPLAY_FIELDS)
        self.assertEqual(archive.normalize_display_times(display, zone),
                         archive.read_csv(archive.UTC_CSV, archive.UTC_FIELDS))


if __name__ == "__main__":
    unittest.main()
