#!/usr/bin/env python3
"""Import a saved Nuka Knights HTML snapshot, or verify/rebuild the offline table.

No network access. Normal C++ builds do not require Python or this script.
"""

import argparse
import csv
import datetime as dt
import hashlib
import io
import json
from pathlib import Path
import re
from zoneinfo import ZoneInfo, ZoneInfoNotFoundError

ROOT = Path(__file__).resolve().parents[1]
CSV = ROOT / "tests/data/nukaknights_history.csv"
DISPLAY_TIMES = ROOT / "tests/data/nukaknights_display_times.csv"
META = ROOT / "data/provenance.json"
OUTPUT = ROOT / "src/core/bundled_data.cpp"
UTC_CSV = ROOT / "tests/data/nukaknights_utc.csv"
UTC_OUTPUT = ROOT / "src/core/bundled_expiries.cpp"
FIELDS = ["start_date", "end_date", "alpha", "bravo", "charlie"]
DISPLAY_FIELDS = FIELDS + ["end_time_displayed"]
UTC_FIELDS = ["source_start_date", "source_end_date", "alpha", "bravo", "charlie",
              "latest_start_utc", "end_utc"]
SOURCE = "https://nukaknights.com/nuke-codes.html?nukecodes_months=120"


def validate(rows):
    if not rows:
        raise ValueError("Archive is empty")
    for row in rows:
        if len(row) != 5:
            raise ValueError(f"Expected five fields: {row}")
        start, end = map(dt.date.fromisoformat, row[:2])
        if start.year < 2019 or end - start != dt.timedelta(days=7):
            raise ValueError(f"Invalid seven-day interval: {row}")
        if not all(re.fullmatch(r"[0-9]{8}", code) for code in row[2:]):
            raise ValueError(f"Invalid launch code: {row}")
    if len({row[2:] for row in rows}) != 52:
        raise ValueError("Expected 52 distinct triplets; investigate possible table changes")


def import_html(raw):
    months = {name: i for i, name in enumerate(
        "Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec".split(), 1)}
    rows = []
    display_times = []
    for block in raw.decode("utf-8").split('class="nukecodes-archive-item')[1:]:
        # Limit to the archive item's known layout; fail instead of silently dropping rows.
        dates = re.findall(r"<span>(\d{1,2})(?:st|nd|rd|th)\s+(\w{3})\s+(\d{4})(?:\s+\(([^<]*)\))?</span>", block)
        codes = re.findall(r'<div class="small font-weight-bold">(Alpha|Bravo|Charlie)</div>\s*<div>\s*([0-9 ]+)\s*</div>', block)
        if len(dates) != 2 or [name for name, _ in codes] != ["Alpha", "Bravo", "Charlie"]:
            raise ValueError("Archive markup changed; inspect importer before updating")
        if dates[0][3]:
            raise ValueError("Start time appeared; review the source precision before updating")
        parsed_dates = [dt.date(int(year), months[month], int(day)).isoformat()
                        for day, month, year, _ in dates]
        row = tuple(parsed_dates + [code.replace(" ", "") for _, code in codes])
        rows.append(row)
        display_times.append(row + (dates[1][3],))
    validate(rows)
    validate_display_times(rows, display_times)
    return sorted(rows), sorted(display_times)


def validate_display_times(rows, display_times):
    if any(len(row) != len(DISPLAY_FIELDS) for row in display_times):
        raise ValueError("Unexpected display-time fields")
    if sorted(row[:-1] for row in display_times) != sorted(rows):
        raise ValueError("Display times do not correspond to the raw archive rows")
    for row in display_times:
        if row[-1] and not re.fullmatch(r"(?:[01][0-9]|2[0-3]):[0-5][0-9]", row[-1]):
            raise ValueError(f"Unrecognized displayed end time (no timezone assumptions): {row[-1]}")


def read_csv(path, fields):
    with path.open(newline="", encoding="utf-8") as stream:
        reader = csv.reader(stream)
        if next(reader) != fields:
            raise ValueError(f"Unexpected CSV header: {path}")
        return [tuple(row) for row in reader]


def normalize_display_times(display_times, zone):
    """Keep the unknown start bounded by its displayed day; never invent a start clock."""
    def utc_text(local):
        value = local.replace(tzinfo=zone)
        if (value.utcoffset() != local.replace(tzinfo=zone, fold=1).utcoffset()
                or value.astimezone(dt.timezone.utc).astimezone(zone).replace(tzinfo=None) != local):
            raise ValueError("Ambiguous or nonexistent source time; an explicit offset is needed")
        return value.astimezone(dt.timezone.utc).isoformat().replace("+00:00", "Z")

    result = []
    for start, end, alpha, bravo, charlie, clock in display_times:
        if not clock:
            raise ValueError("UTC normalization requires a displayed end clock for every row")
        latest_start = dt.datetime.combine(dt.date.fromisoformat(start) + dt.timedelta(days=1), dt.time())
        end_time = dt.datetime.fromisoformat(end + "T" + clock)
        result.append((start, end, alpha, bravo, charlie, utc_text(latest_start), utc_text(end_time)))
    return sorted(result)


def parse_utc(text):
    if not re.fullmatch(r"\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z", text):
        raise ValueError(f"Expected an explicit second-precision UTC instant: {text}")
    return dt.datetime.fromisoformat(text.replace("Z", "+00:00"))


def validate_utc(rows, normalized):
    if any(len(row) != len(UTC_FIELDS) for row in normalized):
        raise ValueError("Unexpected UTC fixture fields")
    if sorted(row[:5] for row in normalized) != sorted(rows):
        raise ValueError("UTC rows do not correspond to the raw archive")
    for row in normalized:
        latest, end = map(parse_utc, row[5:])
        if not dt.timedelta(0) < end - latest < dt.timedelta(days=8):
            raise ValueError("Invalid conservative reference interval")


def csv_bytes(rows, fields=FIELDS):
    stream = io.StringIO(newline="")
    writer = csv.writer(stream, lineterminator="\n")
    writer.writerow(fields)
    writer.writerows(rows)
    return stream.getvalue().encode("utf-8")


def statistics(rows):
    return {
        "raw_records": len(rows),
        "unique_records": len(set(rows)),
        "unique_code_triplets": len({row[2:] for row in rows}),
        "first_start_date": min(row[0] for row in rows),
        "last_start_date": max(row[0] for row in rows),
    }


def generate(rows):
    unique = sorted(set(rows))
    table = list(dict.fromkeys(row[2:] for row in unique))
    lines = [
        "// Generated by tools/update_calendar_data.py; do not edit by hand.",
        "// Source and snapshot hashes: data/provenance.json. Slot IDs are not ISO weeks.",
        "#include <lonedecrypt/core/calendar_predictor.hpp>",
        "", "#include <array>", "", "namespace lonedecrypt::core {", "",
        "std::span<const LaunchCodes> bundled_code_table()", "{",
        f"    static const std::array<LaunchCodes, {len(table)}> table{{{{",
    ]
    lines += ['        {"' + '", "'.join(codes) + '"},' for codes in table]
    lines += ["    }};", "    return table;", "}", "",
              "std::span<const HistoricalWeek> bundled_history()", "{",
              "    using namespace std::chrono;",
              "    struct Row { int year; unsigned month; unsigned day; std::size_t slot; };",
              f"    static constexpr std::array<Row, {len(unique)}> rows{{{{"]
    for row in unique:
        date = dt.date.fromisoformat(row[0])
        lines.append(f"        {{{date.year}, {date.month}, {date.day}, {table.index(row[2:])}}},")
    lines += [
        "    }};",
        "    static const auto history = [] {",
        f"        std::array<HistoricalWeek, {len(unique)}> result{{}};",
        "        const auto table = bundled_code_table();",
        "        for (std::size_t i = 0; i < rows.size(); ++i) {",
        "            const auto& row = rows[i];",
        "            const Date start{year{row.year}, month{row.month}, day{row.day}};",
        "            result[i] = {start, Date{sys_days{start} + days{7}}, table[row.slot]};",
        "        }",
        "        return result;",
        "    }();",
        "    return history;", "}", "", "} // namespace lonedecrypt::core", "",
    ]
    return "\n".join(lines).encode("utf-8")


def generate_expiries(rows, normalized):
    table = list(dict.fromkeys(row[2:] for row in sorted(set(rows))))
    # Equal calendar dates with different clocks remain separate observations.
    entries = sorted({(row[6], table.index(row[2:5])) for row in normalized})
    epoch = dt.datetime(1970, 1, 1, tzinfo=dt.timezone.utc)
    lines = [
        "// Generated by tools/update_calendar_data.py; do not edit by hand.",
        "// UTC expiry observations; no measured start times are implied.",
        "#include <lonedecrypt/core/expiry_predictor.hpp>", "", "#include <array>", "",
        "namespace lonedecrypt::core {", "", "std::span<const CodeExpiry> bundled_expiries()", "{",
        "    struct Row { long long unix_seconds; std::size_t slot; };",
        f"    static constexpr std::array<Row, {len(entries)}> rows{{{{",
    ]
    lines += [f"        {{{int((parse_utc(end) - epoch).total_seconds())}LL, {slot}}},"
              for end, slot in entries]
    lines += [
        "    }};", "    static const auto history = [] {",
        f"        std::array<CodeExpiry, {len(entries)}> result{{}};",
        "        const auto codes = bundled_code_table();",
        "        for (std::size_t i = 0; i < rows.size(); ++i) {",
        "            result[i] = {UtcTime{std::chrono::seconds{rows[i].unix_seconds}}, codes[rows[i].slot]};",
        "        }", "        return result;", "    }();", "    return history;", "}", "",
        "} // namespace lonedecrypt::core", "",
    ]
    return "\n".join(lines).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--import-html", type=Path, help="Saved archive HTML (explicit refresh only)")
    parser.add_argument("--retrieved-on", type=dt.date.fromisoformat)
    parser.add_argument("--source-timezone", help="Verified IANA display zone; required on explicit import")
    parser.add_argument("--check", action="store_true", help="Verify committed files without writing")
    args = parser.parse_args()
    if args.import_html:
        if args.check or not args.retrieved_on or not args.source_timezone:
            parser.error("--import-html requires --retrieved-on and --source-timezone; cannot combine with --check")
        try:
            zone = ZoneInfo(args.source_timezone)
        except ZoneInfoNotFoundError:
            parser.error("Source timezone is unavailable; install IANA tzdata before importing")
        raw = args.import_html.read_bytes()
        rows, display_times = import_html(raw)
        content = csv_bytes(rows)
        display_content = csv_bytes(display_times, DISPLAY_FIELDS)
        normalized = normalize_display_times(display_times, zone)
        validate_utc(rows, normalized)
        utc_content = csv_bytes(normalized, UTC_FIELDS)
        metadata = {
            "source_url": SOURCE,
            "retrieved_on": args.retrieved_on.isoformat(),
            "raw_html_sha256": hashlib.sha256(raw).hexdigest(),
            "csv_sha256": hashlib.sha256(content).hexdigest(),
            "display_times_csv_sha256": hashlib.sha256(display_content).hexdigest(),
            "utc_csv_sha256": hashlib.sha256(utc_content).hexdigest(),
            "source_timezone": args.source_timezone,
            **statistics(rows),
            "date_precision": "Original display dates/clocks are preserved. UTC expiry instants use the explicitly supplied source timezone. Exact starts are unknown; latest_start_utc bounds the displayed start day. Nominal seven-day prediction windows are estimates, not observed validity intervals.",
            "upstream_attribution": "Nuka Knights credits NukaCrypt; they are not independent sources.",
        }
        CSV.write_bytes(content)
        DISPLAY_TIMES.write_bytes(display_content)
        UTC_CSV.write_bytes(utc_content)
        META.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    else:
        if args.retrieved_on or args.source_timezone:
            parser.error("--retrieved-on and --source-timezone require --import-html")
        rows = read_csv(CSV, FIELDS)
        display_times = read_csv(DISPLAY_TIMES, DISPLAY_FIELDS)
        validate(rows)
        validate_display_times(rows, display_times)
        normalized = read_csv(UTC_CSV, UTC_FIELDS)
        validate_utc(rows, normalized)
        metadata = json.loads(META.read_text(encoding="utf-8"))
        if metadata["csv_sha256"] != hashlib.sha256(CSV.read_bytes()).hexdigest():
            raise ValueError("CSV hash does not match provenance")
        if metadata["display_times_csv_sha256"] != hashlib.sha256(DISPLAY_TIMES.read_bytes()).hexdigest():
            raise ValueError("Display-time CSV hash does not match provenance")
        if metadata["utc_csv_sha256"] != hashlib.sha256(UTC_CSV.read_bytes()).hexdigest():
            raise ValueError("UTC CSV hash does not match provenance")
        for key, value in statistics(rows).items():
            if metadata[key] != value:
                raise ValueError(f"Provenance mismatch: {key}")
    generated = generate(rows)
    generated_utc = generate_expiries(rows, normalized)
    if args.check:
        if OUTPUT.read_bytes() != generated:
            raise ValueError("Bundled data is stale; run tools/update_calendar_data.py")
        if UTC_OUTPUT.read_bytes() != generated_utc:
            raise ValueError("Bundled expiries are stale; run tools/update_calendar_data.py")
    else:
        OUTPUT.write_bytes(generated)
        UTC_OUTPUT.write_bytes(generated_utc)
    print(f"Verified {len(rows)} raw records, {len(set(rows))} unique records, 52 triplets")


if __name__ == "__main__":
    main()
