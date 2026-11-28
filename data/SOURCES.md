# Calendar archive: credits, provenance and regression evidence

## Credits & acknowledgements

- [Nuka Knights — Fallout 76 Nuke Codes](https://nukaknights.com/nuke-codes.html?nukecodes_months=120) publishes the calendar intervals and Alpha / Bravo / Charlie codes used here.
- [NukaCrypt](https://nukacrypt.com/) / u/waffle_cop is credited by Nuka Knights as its codes API upstream. These are **one data lineage**, not two independent verification sources. This project did not call the NukaCrypt API.
- The project-supplied `PoC/simplified.md`, §5 route B, inspired the first implementation. The current implementation independently learns per-code date distributions and calendar-phase adjustments; it is no longer a literal port of that predictor. It does not implement the dictionary/fragment solver.
- Fallout 76 and associated names belong to Bethesda / ZeniMax. This is an unofficial community tool, with no affiliation or endorsement. Credits do not grant a license to the sites' articles, images or software; only the factual date/code observations needed for prediction and testing are included.

## Snapshot

Retrieved **2026-11-28**, with hashes recorded in [provenance.json](provenance.json).

| Property | Value |
| --- | --- |
| Raw archive rows | 319 |
| Unique complete rows | 315 |
| Distinct three-silo code tuples | 52 |
| First interval start | 2020-12-09 |
| Last interval start | 2026-11-19 |
| Latest interval end | 2026-11-26 |

The retrieved page does **not** supply the 2019 records claimed by the PoC prose. We do not invent these or treat that prose's historical counts as measurements of this snapshot. The current-code header is not imported as a completed historical week.

[`tests/data/nukaknights_history.csv`](../tests/data/nukaknights_history.csv) preserves all raw rows (sorted), including four exact duplicates, overlapping intervals and contradictory same-date rows. Each interval is seven days. Only exact duplicate rows are removed from the compiled archive. The 52 code tuples are interned in [`src/core/bundled_data.cpp`](../src/core/bundled_data.cpp); slot IDs are opaque table indices, **not ISO week numbers**. Strings preserve leading zeroes.

Dates retain the source's calendar-date precision. Displayed end times have no sufficiently reliable timezone information; they are not converted to UTC or used to assert exact server reset instants. The archived observations are not independently verified game-server truth.

## Reproduce or refresh

Normal builds and tests are offline. Python 3 is optional for C++ consumers; when available, CTest also checks that the generated data matches the CSV and its provenance hash.

```sh
python3 tools/update_calendar_data.py --check
python3 tools/update_calendar_data.py  # deterministically rebuild C++ from committed CSV
```

To deliberately refresh from a downloaded HTML snapshot:

```sh
curl -fL 'https://nukaknights.com/nuke-codes.html?nukecodes_months=120' -o /tmp/nukaknights.html
python3 tools/update_calendar_data.py --import-html /tmp/nukaknights.html --retrieved-on YYYY-MM-DD
cmake --workflow --preset core
```

Replace `YYYY-MM-DD` with the actual retrieval date. The importer validates every row and rejects unexpected markup, malformed codes, non-seven-day intervals or a table with other than 52 tuples. It never downloads data automatically. The raw HTML SHA-256, normalized CSV SHA-256, source URL, retrieval date and counts are recorded. Website HTML, images and scripts are not committed.

When updating, inspect data diffs, update the README credit/snapshot information and **review** test counts and named disagreements. Do not remove conflicting observations merely to improve the score. Tests intentionally fail when snapshot statistics or measured behavior change.

## Calendar model

The model first filters out ineligible target/future-year observations, then groups the remaining history by the entire three-silo code tuple. It unwraps ordinal dates around an observation and takes a median within each source year, followed by a median across years. This gives each year equal weight even if a site published several rows for the same code.

With at least three source years for a code, observations more than three days from that center are excluded from voting. They remain in the archive and are returned as `Prediction.excluded_samples`; this is a model-based outlier judgment, not proof that the publisher was wrong. Test labels are never filtered this way.

For each code, the model also groups annual medians by the leap/non-leap pattern of the current and previous three calendar years. If the target pattern has historical observations, their median supplies the projected center; otherwise the all-year median is used. Each observation is shifted by the difference between target and source pattern centers. Fractional medians are retained without an early/late rounding bias; these are ordinal calendar estimates, not measured reset times. Non-leap centuries are distinguished instead of assuming `year % 4` is sufficient.

The calendar pattern is an empirical explanatory variable, **not a verified four-year server recurrence**. Sparse or changing schedules can still make it wrong. `CalendarMatch` exposes the observed week, projected start day and whether a matching calendar pattern existed. Reset-week nearest-neighbor search now accepts only a 0–3 day tolerance, so a missing week cannot be replaced with one six days away. There are no hardcoded exception dates or code values in the model.

A matching calendar pattern may have only one historical year. Multiple projected votes can therefore share that year's timing estimate: the vote count must not be interpreted as that many independent confirmations of the reset date, or as a probability of correctness.

## Accuracy protocol and measured results

The CSV is read independently by the C++ tests. Compiled data must match the deduplicated fixture exactly. All 52 tuples already occur in the training partition, and the holdout exercises all 52.

| Evaluation | Cases | Previous correct / wrong / unresolved | Current correct / wrong / unresolved |
| --- | ---: | ---: | ---: |
| 2025–2026 reset starts | 100 | 97 / 2 / 1 | 98 / 2 / 0 |
| All seven days of those intervals | 700 | 645 / 53 / 2 | 679 / 16 / 5 |
| Rolling prior-years-only reset starts, 2022–2026 | 259 | 248 / 6 / 5 | 253 / 5 / 1 |
| Rolling prior-years-only calendar days, 2022–2024 | 1,113 | 1,006 / 59 / 48 | 1,039 / 57 / 17 |

Each case compares the **entire Alpha/Bravo/Charlie tuple**, with no per-digit partial credit. The holdout uses only 215 unique observations starting before 2025; source intervals extending into the target year are excluded. No same-year or future-year observations can vote. The 700 daily cases are labeled interval/day samples, not 700 distinct calendar dates: overlapping intervals remain separate observations. The rolling evaluation reuses some holdout observations and is not an independent dataset.

The 2025–2026 partition was inspected during earlier diagnostics and model development. It is a **retrospective regression partition**, not an untouched prospective test set. The tests retain a frozen pre-improvement predictor and verify its original metrics before comparing the new implementation. The 2022–2024 rolling daily comparison also improves, without supplying target/future-year data to model fitting or outlier selection.

The two reset-start disagreements remain `2025-09-17` and `2025-09-23`. They lie in overlapping archive intervals; this makes the labels questionable, but does **not** establish which record was correct in-game. They remain counted as wrong. The former `2026-09-10` 2–2 tie is now resolved after excluding date outliers learned from earlier years, not by changing the tie-breaking rule.

The current 16 daily disagreements consist of 13 labeled days in the two September 2025 intervals and three days (`2026-04-01` through `2026-04-03`) in the interval beginning `2026-03-28`. Five daily cases are unresolved. The missing-week case `2022-03-18`, previously answered with the following week's code, now returns no evidence. These remaining misses and abstentions are counted in full.

All weekly rolling disagreements / abstentions are printed by `core_tests history <csv>` for inspection. Daily accuracy is lower because reset dates drift between years; a date-only calendar model cannot promise exact transition behavior. No daily outliers are hidden from the denominator.

The test suite additionally checks invalid dates/options/codes, leap days and century rules, year wrap, inclusive/exclusive interval boundaries, missing history, duplicate weighting, conflicting intervals, equal-distance nearest neighbors, ordering independence and leading zeroes. New synthetic cases test learned shifts under translated schedules, non-leap-century fallback, fractional medians, outlier provenance, and isolation of model fitting from target/future observations.

It sweeps 2027–2036 in both modes (7,306 queries) for vote/table/projection invariants, including honest no-evidence behavior in calendar gaps (18 queries in this snapshot). **These synthetic future queries are not accuracy evidence**. A complete 52-code table does not guarantee a supported date projection for every day.
