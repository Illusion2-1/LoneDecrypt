# Calendar archive: credits, provenance and regression evidence

## Credits & acknowledgements

- [Nuka Knights — Fallout 76 Nuke Codes](https://nukaknights.com/nuke-codes.html?nukecodes_months=120) publishes the calendar intervals and Alpha / Bravo / Charlie codes used here.
- [NukaCrypt](https://nukacrypt.com/) / u/waffle_cop is credited by Nuka Knights as its codes API upstream. These are **one data lineage**, not two independent verification sources. This project did not call the NukaCrypt API.
- [Nuka Knights — Extended Nuke Codes Week 8th Sept to 15th Sept 2025](https://nukaknights.com/articles/extended-nuke-codes-week-8th-sept-to-15th-sept-2025.html) and [r/fo76 — Launching Nuke Issues](https://www.reddit.com/r/fo76/comments/1njmlhz/launching_nuke_issues/) were consulted on 2026-11-28 to investigate remaining disagreements. They provide incident context, not independently verified day-by-day labels, and are not added to training data.
- Nuka Knights' [German archive](https://nukaknights.com/atomraketen-startcodes.html?nukecodes_months=120), [English registration form](https://nukaknights.com/log-in.html?action=register) and [German registration form](https://nukaknights.com/login.html?action=register) establish the observed locale defaults and cross-check the displayed end times. These are different renderings from the same publisher, not independent code observations.
- [Vault76 / ぬかキャン — September 17–23, 2025](https://vault76.info/archives/45628929.html) and its [older comments](https://vault76.info/archives/45628929/comment.json?p=2) supply a contemporary revised schedule and first-person reset reports. They are investigation evidence, not additional training labels.
- [Bethesda Support — Why are my Nuclear Launch Codes disappearing?](https://help.bethesda.net/app/answers/detail/a_id/43880/~/why-are-my-nuclear-launch-codes-disappearing-in-fallout-76) supplies general expiry guidance, not a dated incident log. Its ET/UTC wording does not distinguish daylight saving time and cannot establish this exceptional week's actual reset.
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

The original date-only fixture retains calendar dates. The original displayed end clocks are preserved separately in [`tests/data/nukaknights_display_times.csv`](../tests/data/nukaknights_display_times.csv), with a separate provenance hash and exact correspondence to all 319 raw rows. A subsequent [timezone investigation](#september-22-timezone-and-reset-verification) establishes `America/New_York` for this snapshot's unauthenticated English rendering. The importer requires an explicitly verified IANA zone; it never infers one from clock text. Original dates/clocks remain unchanged. The additional [`nukaknights_utc.csv`](../tests/data/nukaknights_utc.csv) stores UTC expiry instants and conservative start bounds, with a separate provenance hash. [`bundled_expiries.cpp`](../src/core/bundled_expiries.cpp) compiles 315 unique expiry/code observations using the same 52-code table. The archived observations are not independently verified game-server truth.

## Reproduce or refresh

Normal builds and tests are offline. Python 3.9+ is optional for C++ consumers; when available, CTest also checks that the generated data matches the CSV and its provenance hash.

```sh
python3 tools/update_calendar_data.py --check
python3 tools/update_calendar_data.py  # deterministically rebuild C++ from committed CSV
```

To deliberately refresh from a downloaded HTML snapshot:

```sh
curl -fL 'https://nukaknights.com/nuke-codes.html?nukecodes_months=120' -o /tmp/nukaknights.html
python3 tools/update_calendar_data.py --import-html /tmp/nukaknights.html \
  --retrieved-on YYYY-MM-DD --source-timezone America/New_York
cmake --workflow --preset core
```

Replace `YYYY-MM-DD` with the actual retrieval date and recheck the downloaded page’s display timezone before choosing `--source-timezone`. Explicit import requires IANA timezone data (system data or the Python `tzdata` package). Normal generation and hash checks use the committed UTC CSV and need no timezone database. The importer validates every row and rejects unexpected markup, malformed codes, non-seven-day intervals or a table with other than 52 tuples. The parser preserves displayed end clocks; UTC normalization rejects missing, ambiguous or nonexistent local times. A displayed start clock is also rejected pending a review of the changed source precision. Because starts have only a date, `latest_start_utc` is the next local midnight after that date: an upper bound on the unknown start, not an observed start or a modeled seven-day subtraction. It never downloads data automatically. The raw HTML SHA-256, normalized CSV SHA-256, display-time and UTC CSV SHA-256 hashes, explicit source timezone, source URL, retrieval date and counts are recorded. Website HTML, images and scripts are not committed.

When updating, inspect data diffs, update the README credit/snapshot information and **review** test counts and named disagreements. Do not remove conflicting observations merely to improve the score. Tests intentionally fail when snapshot statistics or measured behavior change.

## Calendar model

The model first filters out ineligible target/future-year observations, then groups the remaining history by the entire three-silo code tuple. It unwraps ordinal dates around an observation and takes a median within each source year, followed by a median across years. This gives each year equal weight even if a site published several rows for the same code.

With at least three source years for a code, observations more than three days from that center are excluded from voting. They remain in the archive and are returned as `Prediction.excluded_samples`; this is a model-based outlier judgment, not proof that the publisher was wrong. Test labels are never filtered this way.

For each code, the model also groups annual medians by the leap/non-leap pattern of the current and previous three calendar years. If the target pattern has historical observations, their median supplies the projected center; otherwise the all-year median is used. Each observation is shifted by the difference between target and source pattern centers. Fractional medians are retained without an early/late rounding bias; these are ordinal calendar estimates, not measured reset times. Non-leap centuries are distinguished instead of assuming `year % 4` is sufficient.

The calendar pattern is an empirical explanatory variable, **not a verified four-year server recurrence**. Sparse or changing schedules can still make it wrong. `CalendarMatch` exposes the observed week, projected start day and whether a matching calendar pattern existed. Reset-week nearest-neighbor search now accepts only a 0–3 day tolerance, so a missing week cannot be replaced with one six days away. There are no hardcoded exception dates or code values in the model.

A matching calendar pattern may have only one historical year. Multiple projected votes can therefore share that year's timing estimate: the vote count must not be interpreted as that many independent confirmations of the reset date, or as a probability of correctness.

## UTC expiry model and measured results

`ExpiryPredictor` accepts explicit second-precision UTC instants. Its model first excludes target-year expiry/nominal-start observations and, under the default `PastYearsOnly`, future observations. It then estimates the recent common UTC clock from the latest eligible expiry year: at least three distinct code tuples are required, each tuple has one vote, conflicting clocks for a tuple abstain but remain in the denominator, and a strict majority is necessary. Without that majority, original clocks are retained. This shared timing estimate is exposed in `reset_clock`; it is not an independent code vote.

Historical expiries are aligned to the nearest occurrence of that daily clock, retaining the original instant on a 12-hour tie. The aligned expiry minus seven days supplies a **modeled** start, whose fractional day is passed through the shared calendar model. Estimates are rounded to seconds and matched as `[start, end)`. Observed expiries are retained separately from estimates in every match. There is no hardcoded midnight reset, September date, code tuple, or incident override. A nominal seven-day window is an empirical forecast, not a measured validity interval; exceptional server delays can still defeat it.

### Matched-instant regression protocol

Both predictors receive the same **214** unique records whose expiry is strictly before `2025-01-01T00:00:00Z`. This excludes the end-of-2024 interval that extends into 2025; the original date benchmark below used 215 starting-before-2025 records with per-query filtering. The 100 evaluation intervals start in 2025–2026. Training and evaluation both cover all 52 tuples.

The source has no exact start times. Sample only within `[latest_start_utc, end_utc)`, where `latest_start_utc` is the next New York midnight after the displayed start date. Do not fabricate reference starts from expiry minus seven days. The six-hour grid is at 00:00, 06:00, 12:00 and 18:00 UTC; the noon test is its 12:00 subset. At identical instants, the old `CalendarPredictor` receives the New York calendar date (00:00 UTC maps to the previous local date; the other grid times have the same date under EST and EDT). Thus the old interface is evaluated using its original display-date semantics.

All eligible interval labels remain, including overlaps and contradictions. Compare the entire three-silo tuple, count abstentions, and index competing labels only for diagnostics after prediction. No target-year incident information enters training or clock fitting. The model and these partitions have been examined during development: these are retrospective regressions, not untouched prospective validation or server-proven accuracy.

| Evaluation | Labeled cases | Date-only interface correct / wrong / unresolved | UTC interface correct / wrong / unresolved |
| --- | ---: | ---: | ---: |
| 2025–2026, UTC noon | 699 | 584 / 111 / 4 | **680 / 15 / 4** |
| 2025–2026, six-hour UTC grid | 2,699 | 2,335 / 350 / 14 | **2,622 / 62 / 15** |
| Rolling prior-years-only UTC noon, 2022–2024 | 1,107 | 886 / 203 / 18 | **1,000 / 91 / 16** |

The rolling test uses the full archive with production year isolation for each query, covers intervals starting in 2022–2024, and stops before 2025 UTC. It supplies additional earlier-year coverage, not an independent publisher. Noon and grid tests overlap; do not add their denominators. In particular, do not compare 699 instant labels directly to the 700 date-only labels below.

### Remaining UTC disagreements

The six-hour evaluation contains **2,646 distinct instants**. Fifty-three instants each have two different reference tuples, producing 106 conflicted labeled cases. A single-answer predictor cannot satisfy both; all remain counted.

| UTC reference category | Cases | Correct | Wrong | Unresolved |
| --- | ---: | ---: | ---: | ---: |
| One tuple recorded at the sampled instant | 2,593 | 2,569 | 9 | 15 |
| Conflicting tuples at the sampled instant | 106 | 53 | 53 | 0 |
| Unfiltered total | 2,699 | 2,622 | 62 | 15 |

Of the 62 mismatches, 53 have another simultaneous archive label supporting the complete prediction. The other **9** have no alternative label supporting them within the conservative reference intervals. They stay unresolved disagreements rather than being excused as conflicts. This classification is about archive support; a single label is still not independently verified server truth. The 15 abstentions also remain in the denominator. At noon, the 15 mismatches split into 14 supported conflicts and one unsupported mismatch (September 23, 2025).

| Unsupported UTC queries | Count | Reference Alpha | Predicted Alpha |
| --- | ---: | --- | --- |
| 2025-09-23 at 00/06/12/18:00; 2025-09-24 at 00:00 | 5 | `45836295` | `24040350` |
| 2025-09-25 at 00:00 | 1 | `24040350` | `80919313` |
| 2025-10-30 and 2026-10-30 at 00:00 | 2 | `54403282` | `82272317` |
| 2026-04-02 at 00:00 | 1 | `69992662` | `12914939` |

These concentrate near irregular expiry/overlap boundaries. The September investigation provides context, but does not adjudicate all these instants. The October rows publish 01:00 UTC expiry while the model changes at 00:00; the April query precedes the conservative start bound of the alternative interval. Preserve these distinctions rather than asserting all nine are algorithm errors or all nine are bad data. Further improvement would require reliable boundary observations.

The generated [`utc_prediction_audit.csv`](utc_prediction_audit.csv) contains all 77 non-matching cases: 62 mismatches plus 15 abstentions, with UTC query, reference expiry, complete codes and classification. Reproduce it with:

```sh
cmake --workflow --preset core
build/core/tests/expiry_tests history tests/data/nukaknights_utc.csv data/utc_prediction_audit.csv
```

Tests pin every aggregate above, verify compiled UTC observations against the independently read CSV, check all 52 tuples, and assert that held-out observations never enter evidence or clock learning. Unit coverage includes exact-second boundaries, equivalent offset representations, leap/New Year behavior, half-second rounding, learned non-midnight clocks, both clock-alignment directions, 12-hour ties, duplicate/conflicting clock votes, outlier provenance and policy isolation. Import tests check DST conversion and reject ambiguous/missing times; IANA-dependent checks explicitly skip if the host lacks timezone data.

Local validation on **2026-11-28**: the Qt-free Release suite passed **6/6**, the Qt Debug suite including application startup passed **7/7**, and the Clang ASan/UBSan suite passed **6/6**. Both diagnostic CSVs were regenerated with the final binaries and compared byte-for-byte. The core library also cross-compiled for Windows x64 (MinGW) and Android arm64 (NDK 27.2); these are compilation checks, not target-device execution. Runtime code has no Qt or timezone-database dependency.

## Original date-only regression results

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

### Audit of all 16 daily disagreements

The evaluation now indexes every holdout interval by date **after prediction**, independently of model fitting. Classification uses the complete three-silo tuple; the table below displays Alpha only for readability. All intervals are half-open `[start, end)`.

| Query dates | Cases | Reference Alpha | Predicted Alpha | Another reference interval supporting the prediction | Classification |
| --- | ---: | --- | --- | --- | --- |
| 2025-09-17 through 2025-09-21 | 5 | `45836295` | `24040350` | 2025-09-15 / 2025-09-22 | Conflicting labels |
| 2025-09-23 | 1 | `45836295` | `24040350` | 2025-09-23 / 2025-09-30 | Conflicting labels |
| 2025-09-24 through 2025-09-29 | 6 | `24040350` | `80919313` | 2025-09-24 / 2025-10-01 | Conflicting labels |
| 2026-04-01 through 2026-04-03 | 3 | `69992662` | `12914939` | 2026-04-01 / 2026-04-08 | Conflicting labels |
| 2025-09-22 | 1 | `45836295` | `24040350` | None under the date-only `[start, end)` interpretation | Truncated end boundary; contemporary schedule supports prediction, exact server validity not proven |

**15 disagreements have another contemporaneous archive label supporting the entire prediction.** This makes them inconclusive as evidence of a model error; it does not prove that the predictions were accepted in-game. In particular, the April 1–3 cases must not simply be classified as an early-switch algorithm defect: the archive explicitly also assigns the predicted code to April 1–8.

On September 22 the earlier `24040350` interval is treated as ended **by the date-only fixture**, so it does not supply a same-date label in that index. All four eligible source years vote for `24040350`. The source boundary is **2025-09-22 20:00 EDT = 2025-09-23 00:00 UTC**, as verified below. Truncation excludes the first 20 hours of the English display date from the reference index, even though the original interval still covers them. This establishes a reference-precision defect; it does not establish that the publisher's boundary was the actual server reset.

The display-time sidecar preserves the observation and a regression test verifies it. Contemporary evidence now favors the predicted tuple on September 22 and a reference-label/time-semantics error. The original mismatch stays counted for reproducibility; it is not a proven algorithm error or a server-verified success. See the separate [verification record](september_22_verification.json), whose interpretation does not overwrite the date-only audit CSV.

The community publisher's [September 9 report](https://nukaknights.com/articles/extended-nuke-codes-week-8th-sept-to-15th-sept-2025.html) describes overlapping code weeks and says previous codes might remain active, attributing this to a game calendar bug. A [September 17 discussion](https://www.reddit.com/r/fo76/comments/1njmlhz/launching_nuke_issues/) also discusses overlaps and gives the `24040350 / 48194248 / 07822996` tuple, but does not establish September 22 validity. This supports considering real operational exceptions, rather than assuming every overlap is a transcription error. It is not a Bethesda confirmation or a validation of all 15 disputed dates. A further daily-update thread encountered a CAPTCHA and was not used as evidence.

The unchanged 700 labeled cases cover **685 distinct dates**. Fifteen dates each have two different code tuples. Thus a deterministic predictor providing one tuple per date can satisfy at most **685/700 labels**, even if it knew every label in advance. Abstaining can avoid wrong answers, but cannot increase this ceiling. Changing the output on a conflicted date merely trades which of its two labels is matched.

| Reference category | Labeled cases | Correct | Wrong | Unresolved |
| --- | ---: | ---: | ---: | ---: |
| One tuple recorded for the date | 670 | 664 | 1 | 5 |
| Conflicting tuples recorded for the date | 30 | 15 | 15 | 0 |
| Original unfiltered total | 700 | 679 | 16 | 5 |

The one-tuple subset is **not** independently verified ground truth. These additional rows explain the original score; they do not replace its denominator or reclassify all contradictions as successful predictions.

The complete machine-readable audit is [daily_error_audit.csv](daily_error_audit.csv), including all three expected/predicted codes and supporting interval references. Its `unambiguous_mismatch` category means unambiguous **within the normalized date-only labels**, not an established game-server error; the displayed clocks require the separate precision review above. Reproduce it with:

```sh
cmake --workflow --preset core
build/core/tests/core_tests history tests/data/nukaknights_history.csv data/daily_error_audit.csv
```

CTest now verifies the date index, half-open boundaries, duplicate-label behavior, the single-answer ceiling, and every remaining classification. A prediction unsupported by **any** of a date's conflicting labels is separately classified as an unsupported prediction, not excused as a data conflict. The reference index is confined to tests; target/future observations are never supplied to the predictor.

### September 22 timezone and reset verification

Checked **2026-11-28**. The [verification JSON](september_22_verification.json) records source URLs, retrieval hashes, the original fixture hashes, comparison counts and separate archive/report interpretations. The investigation itself left the original date labels and predictor rules unchanged; the subsequent UTC implementation is documented separately above.

**Display timezone.** The unauthenticated [English registration form](https://nukaknights.com/log-in.html?action=register) selects `America/New_York`; its [German counterpart](https://nukaknights.com/login.html?action=register) selects `Europe/Berlin`. The English page also explains that account settings can personalize displayed dates. We independently parsed the [German archive](https://nukaknights.com/atomraketen-startcodes.html?nukecodes_months=120) and compared a multiset of `(Alpha, Bravo, Charlie, UTC end instant)` after converting each locale's end clock with Python `zoneinfo`: **319/319 rows matched**, with no missing clocks or unmatched rows. The re-fetched English date/code/clock rows exactly match the original fixture. Thus the defaults are supported by the entire snapshot, including daylight-saving changes, rather than guessed from one `20:00` label. The two language pages are one data source.

For the predicted `24040350 / 48194248 / 07822996` interval, the same published end instant is:

| Display zone | Date and time |
| --- | --- |
| English default, America/New_York (EDT, UTC−04:00) | 2025-09-22 20:00 |
| German default, Europe/Berlin (CEST, UTC+02:00) | 2025-09-23 02:00 |
| UTC | 2025-09-23 00:00 |
| Asia/Shanghai (Beijing, UTC+08:00) | 2025-09-23 08:00 |

The interval starts on September 15 in English and September 16 in German; neither archive displays a start clock. Do not infer exact starts by subtracting seven 24-hour periods, especially across daylight-saving transitions. In UTC or Beijing calendar terms, the entire September 22 day precedes this published end boundary. A bare `Date` in the retained `CalendarPredictor` API does not specify either zone or a time of day. The new `ExpiryPredictor` uses explicit instants without redefining the old API or silently shifting its training dates.

**Actual reset evidence.** The [contemporary Vault76 weekly report](https://vault76.info/archives/45628929.html) assigns the predicted triple to September 18 at 09:00 through September 25, with the next triple starting September 25 at 09:00. Its September 19 note says both the reset date and time shifted. The article's datetime uses `+09:00`; interpreting this Japanese site's schedule as JST gives September 18 **00:00 UTC / 08:00 Beijing**, with the next scheduled boundary September 25 at the same UTC time.

The report's [older-comment JSON](https://vault76.info/archives/45628929/comment.json?p=2), used by its normal “load previous comments” control, contains two useful first-person observations:

- Comment **15**, posted September 17 at **22:14**, reports that the September 9–16 codes were still required, after two failures.
- Comment **24**, posted September 18 at **09:02**, reports receiving the missile-code self-destruct notice at **09:00** that morning.

These are anonymous reports with no stated platform; their timestamps have no explicit offset, so JST follows the site's context. The second corroborates a reset observation, not successful entry of all three codes. The revised schedule and these comments are related evidence, not multiple independent server measurements. No timestamped September 22 launch proof or official incident log was found. The [general Bethesda expiry FAQ](https://help.bethesda.net/app/answers/detail/a_id/43880/~/why-are-my-nuclear-launch-codes-disappearing-in-fallout-76) cannot settle this: it is not a dated incident report and its 19:00 ET / 00:00 UTC equivalence only fits standard time, not September EDT.

**Assessment.** The best-supported interpretation is that September 22 falls inside the revised code week and the predictor's triple is correct for that day; this remains an inference from contemporary schedule/report evidence. The original archive combines contradictory intervals with a displayed expiry that differs from the revised schedule, and date truncation then removes the alternative label for September 22. Classify this as **likely reference-label/time-semantics error**, not an established algorithm failure. The clock conversion is confirmed for the retrieved snapshot; the exact all-server transition and all-silo validity are not proven. This does not turn all 15 other conflicts into false positives: the September 17 report, for example, suggests a real early-switch risk near the delayed reset.

This audit does not justify a date-specific prediction override. A special case for September 22, choosing the most recently starting holdout interval, or using the alternate holdout label as training input would be retrospective fitting rather than improved forecasting. The UTC implementation and matched-instant benchmark above follow these findings: retain precision, distinguish modeled starts from observations, and keep target-year incident evidence out of forecast training. They are reported alongside the unchanged original benchmark, with all conflicting labels preserved. September 22 at 00/06/12/18/23:00 UTC is pinned as a regression of the historical model, not asserted to be independently server-verified.

All weekly rolling disagreements / abstentions are printed by `core_tests history <csv>` for inspection. Daily accuracy is lower because reset dates drift between years; a date-only calendar model cannot promise exact transition behavior. No daily outliers are hidden from the denominator.

The test suite additionally checks invalid dates/options/codes, leap days and century rules, year wrap, inclusive/exclusive interval boundaries, missing history, duplicate weighting, conflicting intervals, equal-distance nearest neighbors, ordering independence and leading zeroes. New synthetic cases test learned shifts under translated schedules, non-leap-century fallback, fractional medians, outlier provenance, and isolation of model fitting from target/future observations.

It sweeps 2027–2036 in both modes (7,306 queries) for vote/table/projection invariants, including honest no-evidence behavior in calendar gaps (18 queries in this snapshot). **These synthetic future queries are not accuracy evidence**. A complete 52-code table does not guarantee a supported date projection for every day.
