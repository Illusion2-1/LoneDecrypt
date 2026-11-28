#include <lonedecrypt/core/calendar_predictor.hpp>
#include "history_audit.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

using namespace lonedecrypt::core;
using namespace std::chrono;

namespace {

void require(bool condition, std::string_view message)
{
    if (!condition) {
        throw std::runtime_error(std::string{message});
    }
}

template<class F>
void rejects(F operation)
{
    try {
        operation();
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::runtime_error("Expected std::invalid_argument");
}

Date date(int y, unsigned m, unsigned d)
{
    return year{y} / month{m} / day{d};
}

Date parse_date(const std::string& text)
{
    require(text.size() == 10 && text[4] == '-' && text[7] == '-', "Bad fixture date");
    const auto result = date(std::stoi(text.substr(0, 4)),
                             static_cast<unsigned>(std::stoi(text.substr(5, 2))),
                             static_cast<unsigned>(std::stoi(text.substr(8, 2))));
    require(result.ok(), "Invalid fixture date");
    return result;
}

std::string date_text(Date value)
{
    const auto pad = [](unsigned n) { return (n < 10 ? "0" : "") + std::to_string(n); };
    return std::to_string(int(value.year())) + "-" + pad(unsigned(value.month()))
        + "-" + pad(unsigned(value.day()));
}

const LaunchCodes a{"00000001", "02000002", "00300003"};
const LaunchCodes b{"10000000", "20000000", "30000000"};
const LaunchCodes c{"40000000", "50000000", "60000000"};
const LaunchCodes d{"70000000", "80000000", "90000000"};

HistoricalWeek week(Date start, LaunchCodes codes = a)
{
    return {start, Date{sys_days{start} + days{7}}, std::move(codes)};
}

PredictionOptions reset(int tolerance = 3)
{
    return {PredictionMode::ResetWeek, EvidencePolicy::PastYearsOnly, tolerance};
}

bool matches(const Prediction& prediction, const LaunchCodes& codes)
{
    return prediction.codes() && *prediction.codes() == codes;
}

void unit_tests()
{
    const CalendarPredictor empty{{}};
    require(empty.predict(date(2026, 1, 1)).status == PredictionStatus::NoEvidence, "Empty archive");
    for (auto bad : {date(2018, 12, 31), date(2026, 2, 29), date(2100, 2, 29),
                     date(2026, 13, 1), date(2026, 1, 0), date(10000, 1, 1)}) {
        rejects([&] { (void)empty.predict(bad); });
    }
    (void)empty.predict(date(2028, 2, 29));
    (void)empty.predict(date(2400, 2, 29));
    (void)empty.predict(date(9999, 12, 31));
    rejects([&] { (void)empty.predict(date(2026, 1, 1), reset(-1)); });
    rejects([&] { (void)empty.predict(date(2026, 1, 1), reset(4)); });
    rejects([&] { (void)empty.predict(date(2026, 1, 1), reset(184)); });
    rejects([&] { (void)empty.predict(date(2026, 1, 1), {static_cast<PredictionMode>(42)}); });
    rejects([&] { (void)empty.predict(date(2026, 1, 1),
                                    {PredictionMode::ResetWeek, static_cast<EvidencePolicy>(42)}); });

    auto invalid = std::array{week(date(2025, 1, 1))};
    for (const auto& bad : {"1234567", "123456789", "1234567x", "+1234567", " 1234567", "１２３４５６７８"}) {
        invalid[0].codes.alpha = bad;
        rejects([&] { CalendarPredictor predictor{invalid}; });
    }
    invalid[0] = week(date(2025, 1, 1));
    invalid[0].codes.bravo = "";
    rejects([&] { CalendarPredictor predictor{invalid}; });
    invalid[0] = week(date(2025, 1, 1));
    invalid[0].codes.charlie = "0000000!";
    rejects([&] { CalendarPredictor predictor{invalid}; });
    invalid[0] = week(date(2025, 1, 1));
    invalid[0].end = date(2025, 1, 7);
    rejects([&] { CalendarPredictor predictor{invalid}; });
    invalid[0].start = date(2025, 2, 30);
    rejects([&] { CalendarPredictor predictor{invalid}; });

    std::vector records{week(date(2023, 7, 3)), week(date(2023, 7, 10), b)};
    CalendarPredictor predictor{records};
    require(matches(predictor.predict(date(2025, 7, 9)), a), "Day mode must not switch midweek");
    require(matches(predictor.predict(date(2025, 7, 9), reset()), b), "Reset mode selects nearest start");
    require(matches(predictor.predict(date(2025, 7, 3)), a), "Start inclusive");
    require(matches(predictor.predict(date(2025, 7, 10)), b), "End exclusive");
    require(!predictor.predict(date(2025, 7, 2)).codes(), "Day mode must not fill gaps");
    require(!predictor.predict(date(2025, 7, 9), reset(0)).codes(), "Tolerance zero");
    require(matches(predictor.predict(date(2025, 7, 9), reset(1)), b), "Tolerance inclusive");
    require(!predictor.predict(date(2023, 7, 3), reset()).codes(), "Exclude same year");
    require(!predictor.predict(date(2022, 7, 3), reset()).codes(), "Exclude future by default");
    require(matches(predictor.predict(date(2022, 7, 3),
                                     {PredictionMode::ResetWeek, EvidencePolicy::OtherYears}), a),
            "Explicit leave-one-year-out option");
    records.front().codes = c;
    require(matches(predictor.predict(date(2025, 7, 3)), a), "Constructor owns input data");

    records = {week(date(2021, 1, 9)), week(date(2021, 1, 11), b)};
    auto result = CalendarPredictor{records}.predict(date(2025, 1, 10), reset());
    require(result.status == PredictionStatus::Ambiguous && result.voting_years == 0
                && result.conflicting_years == 1 && result.evidence.front().matches.size() == 2,
            "Equidistant conflicting samples must abstain");
    records.back().codes = a;
    result = CalendarPredictor{records}.predict(date(2025, 1, 10), reset());
    require(matches(result, a) && result.voting_years == 1, "Same-code ties cast only one vote");

    records = {week(date(2021, 1, 1)), week(date(2021, 1, 4), b)};
    result = CalendarPredictor{records}.predict(date(2025, 1, 5));
    require(result.status == PredictionStatus::Ambiguous && result.conflicting_years == 1,
            "Overlapping conflicting intervals must abstain");
    records = {week(date(2021, 1, 1)), week(date(2021, 1, 1), b)};
    require(CalendarPredictor{records}.predict(date(2025, 1, 1), reset()).conflicting_years == 1,
            "Same-date conflicting codes are not silently deduplicated");

    records = {week(date(2021, 5, 1)), week(date(2022, 5, 1)), week(date(2023, 5, 1), b)};
    records.insert(records.end(), 100, records.back());
    predictor = CalendarPredictor{records};
    result = predictor.predict(date(2025, 5, 1), reset());
    require(predictor.history().size() == 3 && matches(result, a) && result.voting_years == 3
                && result.candidates.front().votes == 2, "Duplicates cannot inflate votes");
    std::reverse(records.begin(), records.end());
    const auto reordered = CalendarPredictor{records}.predict(date(2025, 5, 1), reset());
    require(matches(reordered, a) && reordered.candidates.front().votes == 2
                && reordered.evidence.front().year == result.evidence.front().year,
            "Input order must not determine outcome");
    records = {week(date(2021, 5, 1)), week(date(2022, 5, 1), b)};
    result = CalendarPredictor{records}.predict(date(2025, 5, 1), reset());
    require(result.status == PredictionStatus::Ambiguous && result.candidates.size() == 2
                && result.candidates.front().codes == a, "Tie ordering and no asserted answer");
    records = {week(date(2020, 5, 1)), week(date(2021, 5, 1)), week(date(2022, 5, 1), b),
               week(date(2023, 5, 1), c), week(date(2024, 5, 1), d)};
    require(CalendarPredictor{records}.predict(date(2025, 5, 1), reset()).status == PredictionStatus::Ambiguous,
            "Plurality without a majority is not a reliable result");

    for (int source_year : {2023, 2024}) {
        const std::array boundary{week(date(source_year, 12, 31))};
        CalendarPredictor year_end{boundary};
        require(!year_end.predict(date(2026, 1, 1), reset(0)).codes(), "Dec 31 differs from Jan 1");
        require(matches(year_end.predict(date(2026, 1, 1), reset(1)), a), "Circular year distance is one day");
        require(matches(year_end.predict(date(2026, 1, 1)), a), "Interval wraps into January");
        require(!year_end.predict(date(2026, 1, 7)).codes(), "Wrapped interval end exclusive");
        require(!year_end.predict(date(source_year + 1, 1, 1), reset()).codes(),
                "Exclude source intervals extending into target year");
    }
    const std::array leap{week(date(2024, 2, 29))};
    CalendarPredictor leap_predictor{leap};
    require(matches(leap_predictor.predict(date(2028, 2, 29), reset(0)), a), "Leap day is valid");
    require(matches(leap_predictor.predict(date(2025, 3, 1), reset(0)), a), "Base coordinates use ordinal days");
    require(!leap_predictor.predict(date(2025, 2, 28), reset(0)).codes(), "Do not collapse leap day");
    std::cout << "Unit checks passed: validation, evidence isolation, votes, intervals, leap/year boundaries\n";
}

void model_tests()
{
    const std::array gap{week(date(2021, 3, 10), a), week(date(2021, 3, 24), b)};
    const auto missing = CalendarPredictor{gap}.predict(date(2022, 3, 18), reset());
    require(missing.status == PredictionStatus::NoEvidence && !missing.codes(),
            "A missing historical week must not be replaced with a reset six days away");

    // Learn an offset from observations rather than hardcoding a particular day,
    // code value or year. Shift the entire synthetic schedule and repeat.
    for (unsigned shift : {0u, 9u}) {
        std::vector<HistoricalWeek> records;
        for (int y : {2021, 2022, 2023, 2024}) {
            records.push_back(week(date(y, 1, (y == 2021 ? 6u : 7u) + shift), a));
        }
        CalendarPredictor predictor{records};
        const auto result = predictor.predict(date(2025, 1, 6 + shift));
        require(matches(result, a) && result.voting_years == 4, "Learned calendar alignment");
        for (const auto& evidence : result.evidence) {
            for (const auto& match : evidence.matches) {
                require(match.calendar_phase_matched && match.projected_start_day == 5 + shift,
                        "Expose both the original observation and learned projection");
            }
        }
        std::reverse(records.begin(), records.end());
        const auto shuffled = CalendarPredictor{records}.predict(date(2025, 1, 6 + shift));
        require(matches(shuffled, a) && shuffled.voting_years == result.voting_years,
                "Learned alignment must be independent of input order");

        // Target/future samples must not influence centers, outlier rejection or
        // phase selection, even when they repeat a previously seen code.
        records.push_back(week(date(2025, 4, 1), a));
        records.push_back(week(date(2026, 4, 1), a));
        records.push_back(week(date(2026, 1, 6 + shift), b));
        const auto poisoned = CalendarPredictor{records}.predict(date(2025, 1, 6 + shift));
        require(matches(poisoned, a) && poisoned.voting_years == 4 && poisoned.excluded_samples.empty(),
                "Model fitting leaked target/future samples");
        for (std::size_t i = 0; i < poisoned.evidence.size(); ++i) {
            const auto& observed = poisoned.evidence[i].matches.front();
            const auto& original = result.evidence[i].matches.front();
            require(observed.observed == original.observed
                        && observed.projected_start_day == original.projected_start_day,
                    "Target/future data changed a projected date");
        }
    }

    std::vector outliers{week(date(2021, 9, 1), a), week(date(2022, 9, 2), a),
                         week(date(2023, 9, 10), a), week(date(2021, 9, 9), b),
                         week(date(2022, 9, 9), b), week(date(2023, 9, 9), b)};
    const auto suspicious = outliers[2];
    outliers.insert(outliers.end(), 100, suspicious);
    const CalendarPredictor filtered{outliers};
    const auto filtered_result = filtered.predict(date(2025, 9, 10), reset());
    require(matches(filtered_result, b) && filtered_result.excluded_samples == std::vector{suspicious},
            "A repeated publication must not overrule the multi-year date cluster");
    require(filtered.history().size() == 6, "Outlier observations must remain in the archive");
    for (const auto& evidence : filtered_result.evidence) {
        for (const auto& match : evidence.matches) {
            require(match.observed != suspicious, "Excluded outlier voted anyway");
        }
    }
    const std::array sparse{week(date(2021, 9, 1)), week(date(2022, 9, 10))};
    require(CalendarPredictor{sparse}.predict(date(2025, 9, 1), reset()).excluded_samples.empty(),
            "Two years cannot establish which observation is an outlier");

    // 2100 is not a leap year. A modulo-four shortcut would incorrectly treat it
    // like 2096, rather than using the all-years fallback.
    const std::array century{week(date(2096, 1, 7)), week(date(2097, 1, 7)),
                             week(date(2098, 1, 7)), week(date(2099, 1, 7))};
    const auto result = CalendarPredictor{century}.predict(date(2100, 1, 7));
    require(matches(result, a), "Century fallback prediction");
    for (const auto& evidence : result.evidence) {
        require(!evidence.matches.front().calendar_phase_matched, "Non-leap century phase distinction");
    }

    // Preserve fractional medians as estimates instead of introducing a fixed
    // early/late rounding bias at reset boundaries.
    const std::array fractional{week(date(2021, 5, 1)), week(date(2022, 5, 2))};
    const auto middle = CalendarPredictor{fractional}.predict(date(2023, 5, 2), reset());
    require(matches(middle, a) && middle.evidence.front().matches.front().projected_start_day == 120.5,
            "Fractional calendar median");
    const std::array year_end{week(date(2021, 12, 31)), week(date(2024, 12, 31))};
    const auto clamped = CalendarPredictor{year_end}.predict(date(2026, 12, 31));
    require(matches(clamped, a) && clamped.evidence.front().matches.front().projected_start_day == 364,
            "Date-only API retains its original final-day clamp");
    std::cout << "Model checks passed: missing weeks, learned offsets, outliers, isolation and century fallback\n";
}

void audit_tests()
{
    using namespace history_audit;
    const std::array overlapping{week(date(2025, 1, 1), a), week(date(2025, 1, 5), b)};
    const auto index = index_intervals(overlapping);
    const auto summary = summarize(index);
    require(summary.labeled_cases == 14 && summary.distinct_dates == 11
                && summary.conflicting_dates == 3 && summary.conflicting_cases == 6
                && summary.maximum_single_answer_matches == 11,
            "Overlapping intervals and single-answer ceiling");
    require(index.at(date(2025, 1, 8)).labels.size() == 1
                && !index.contains(date(2025, 1, 12)), "Reference interval ends are exclusive");
    const auto& conflict = index.at(date(2025, 1, 5));
    require(assess(conflict, a, &b) == Verdict::ConflictingLabels,
            "A contradictory label actually supports this prediction");
    require(assess(conflict, a, &c) == Verdict::UnsupportedByConflictingLabels,
            "Do not excuse an unsupported prediction just because labels conflict");
    require(assess(conflict, a, nullptr) == Verdict::Unresolved, "Abstention remains visible");
    require(assess(conflict, a, &a) == Verdict::Match, "Raw-label matches are still counted");
    const auto& consistent = index.at(date(2025, 1, 2));
    require(assess(consistent, a, &b) == Verdict::UnambiguousMismatch,
            "Nonconflicting mismatch stays a mismatch");
    rejects([&] { (void)assess(consistent, c, &a); });

    const std::array same_codes{overlapping[0], overlapping[0], week(date(2025, 1, 5), a)};
    const auto repeated = summarize(index_intervals(same_codes));
    require(repeated.labeled_cases == 21 && repeated.conflicting_dates == 0
                && repeated.maximum_single_answer_matches == 21,
            "Repeated identical labels must not be called contradictory");
    const auto no_data = summarize(index_intervals({}));
    require(no_data.labeled_cases == 0 && no_data.maximum_single_answer_matches == 0,
            "Empty reference audit");
    std::cout << "Audit checks passed: overlaps, half-open dates, duplicates and unsupported predictions\n";
}

std::vector<HistoricalWeek> read_fixture(const char* path)
{
    std::ifstream input{path};
    require(bool(input), "Cannot open history fixture");
    std::string line;
    std::getline(input, line);
    require(line == "start_date,end_date,alpha,bravo,charlie", "Unexpected fixture header");
    std::vector<HistoricalWeek> rows;
    while (std::getline(input, line)) {
        std::istringstream stream{line};
        std::vector<std::string> fields;
        std::string value;
        while (std::getline(stream, value, ',')) {
            fields.push_back(value);
        }
        require(fields.size() == 5, "Malformed fixture row");
        rows.push_back({parse_date(fields[0]), parse_date(fields[1]), {fields[2], fields[3], fields[4]}});
    }
    require(input.eof(), "Error reading fixture");
    return rows;
}

// Frozen pre-improvement implementation, kept only as a regression comparator.
// It deliberately retains unadjusted ordinal dates and the twelve-day search.
Prediction legacy_predict(Date target, std::span<const HistoricalWeek> history, PredictionMode mode)
{
    const auto doy = [](Date x) { return (sys_days{x} - sys_days{x.year() / January / 1}).count(); };
    const auto length = [](Date x) { return x.year().is_leap() ? 366 : 365; };
    std::map<int, std::pair<long long, std::set<LaunchCodes>>> years;
    for (const auto& row : history) {
        if (row.end.year() >= target.year()) {
            continue;
        }
        long long distance = 0;
        if (mode == PredictionMode::ResetWeek) {
            distance = std::min({std::abs(doy(row.start) - doy(target)),
                                doy(row.start) + length(target) - doy(target),
                                doy(target) + length(row.start) - doy(row.start)});
            if (distance > 12) {
                continue;
            }
        } else {
            const auto start = std::min(doy(row.start), static_cast<decltype(doy(row.start))>(length(target) - 1));
            if ((doy(target) - start + length(target)) % length(target) >= 7) {
                continue;
            }
        }
        const int year = int(row.start.year());
        if (!years.contains(year) || distance < years.at(year).first) {
            years[year] = {distance, {row.codes}};
        } else if (distance == years.at(year).first) {
            years[year].second.insert(row.codes);
        }
    }
    Prediction result{target, mode, PredictionStatus::NoEvidence, {}, {}, 0, 0, {}};
    std::map<LaunchCodes, std::size_t> votes;
    for (const auto& [year, entry] : years) {
        if (entry.second.size() == 1) {
            ++votes[*entry.second.begin()];
            ++result.voting_years;
        }
    }
    for (const auto& [codes, count] : votes) {
        result.candidates.push_back({codes, count});
    }
    std::sort(result.candidates.begin(), result.candidates.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.votes != rhs.votes ? lhs.votes > rhs.votes : lhs.codes < rhs.codes;
    });
    if (!years.empty()) {
        result.status = !result.candidates.empty() && result.candidates.front().votes > result.voting_years / 2
            ? PredictionStatus::Predicted : PredictionStatus::Ambiguous;
    }
    return result;
}

struct Accuracy {
    int total = 0;
    int correct = 0;
    int wrong = 0;
    int unresolved = 0;

    void add(const Prediction& prediction, const LaunchCodes& actual)
    {
        ++total;
        if (matches(prediction, actual)) {
            ++correct;
        } else if (prediction.codes()) {
            ++wrong;
        } else {
            ++unresolved;
        }
    }

    void print(std::string_view label) const
    {
        std::cout << label << ": " << correct << '/' << total << " correct triplets ("
                  << correct * 3 << '/' << total * 3 << " silo codes), "
                  << wrong << " wrong, " << unresolved << " unresolved\n";
    }
};

void history_tests(const char* fixture, const char* diagnostic_path = nullptr)
{
    auto raw = read_fixture(fixture);
    require(raw.size() == 319, "Archive raw record count changed; review provenance");
    CalendarPredictor archive{raw};
    require(archive.history().size() == 315, "Unexpected deduplication count");
    const auto bundled = bundled_history();
    require(std::equal(bundled.begin(), bundled.end(), archive.history().begin(), archive.history().end()),
            "Compiled archive differs from independent CSV fixture");
    const auto table = bundled_code_table();
    const std::set<LaunchCodes> table_set{table.begin(), table.end()};
    require(table.size() == 52 && table_set.size() == 52, "Complete unique static table");
    std::set<std::string> individual_codes;
    for (const auto& codes : table) {
        individual_codes.insert(codes.alpha);
        individual_codes.insert(codes.bravo);
        individual_codes.insert(codes.charlie);
    }
    require(individual_codes.size() == 156 && individual_codes.contains("06979747")
                && individual_codes.contains("08322063"), "Unique silo codes and preserved leading zeroes");

    std::vector<HistoricalWeek> training;
    std::vector<HistoricalWeek> holdout;
    std::set<LaunchCodes> training_codes;
    for (const auto& row : archive.history()) {
        if (int(row.start.year()) < 2025) {
            training.push_back(row);
            training_codes.insert(row.codes);
        } else {
            holdout.push_back(row);
        }
    }
    require(training.size() == 215 && holdout.size() == 100, "Forward holdout partition changed");
    require(training_codes == table_set, "All 52 triplets must be known before holdout starts");
    // This index is an evaluation oracle only. It is never passed to predictor,
    // which continues to receive exclusively the pre-2025 training partition.
    const auto reference = history_audit::index_intervals(holdout);
    const auto reference_stats = history_audit::summarize(reference);
    require(reference_stats.labeled_cases == 700 && reference_stats.distinct_dates == 685
                && reference_stats.conflicting_dates == 15 && reference_stats.conflicting_cases == 30
                && reference_stats.maximum_single_answer_matches == 685,
            "Reference consistency changed; review the snapshot");
    std::ofstream diagnostics;
    if (diagnostic_path != nullptr) {
        diagnostics.open(diagnostic_path);
        require(bool(diagnostics), "Cannot create diagnostics file");
        diagnostics << "reference_start,reference_end,query_date,expected_alpha,expected_bravo,expected_charlie,"
                       "predicted_alpha,predicted_bravo,predicted_charlie,classification,supporting_reference_intervals\n";
    }
    CalendarPredictor predictor{training};
    Accuracy weekly, daily, legacy_weekly, legacy_daily;
    Accuracy consistent_daily, conflicting_daily;
    int conflict_supported_errors = 0;
    int conflict_unsupported_errors = 0;
    std::set<std::string> unambiguous_error_dates;
    std::set<std::string> wrong_dates;
    std::set<std::string> unresolved_dates;
    std::set<std::string> daily_wrong_cases;
    std::set<LaunchCodes> tested_codes;
    for (const auto& row : holdout) {
        tested_codes.insert(row.codes);
        const auto prediction = predictor.predict(row.start, reset());
        weekly.add(prediction, row.codes);
        if (!matches(prediction, row.codes)) {
            (prediction.codes() ? wrong_dates : unresolved_dates).insert(date_text(row.start));
        }
        for (const auto& evidence : prediction.evidence) {
            require(evidence.year < 2025, "Holdout leak into prediction evidence");
        }
        legacy_weekly.add(legacy_predict(row.start, training, PredictionMode::ResetWeek), row.codes);
        // Query every day of each held-out week. Conflicting source intervals are
        // deliberately still scored; this is 700 labeled cases, not 700 unique days.
        for (int offset = 0; offset < 7; ++offset) {
            const Date target{sys_days{row.start} + days{offset}};
            const auto day_prediction = predictor.predict(target);
            daily.add(day_prediction, row.codes);
            const auto& labels = reference.at(target);
            (labels.labels.size() == 1 ? consistent_daily : conflicting_daily).add(day_prediction, row.codes);
            const auto verdict = history_audit::assess(labels, row.codes, day_prediction.codes());
            conflict_supported_errors += verdict == history_audit::Verdict::ConflictingLabels;
            conflict_unsupported_errors += verdict == history_audit::Verdict::UnsupportedByConflictingLabels;
            if (verdict == history_audit::Verdict::UnambiguousMismatch) {
                unambiguous_error_dates.insert(date_text(target));
            }
            if (day_prediction.codes() && !matches(day_prediction, row.codes)) {
                daily_wrong_cases.insert(date_text(row.start) + ":" + date_text(target));
                if (diagnostic_path != nullptr) {
                    const auto& predicted = *day_prediction.codes();
                    diagnostics << date_text(row.start) << ',' << date_text(row.end) << ',' << date_text(target) << ','
                                << row.codes.alpha << ',' << row.codes.bravo << ',' << row.codes.charlie << ','
                                << predicted.alpha << ',' << predicted.bravo << ',' << predicted.charlie << ','
                                << (verdict == history_audit::Verdict::ConflictingLabels ? "conflicting_labels"
                                    : verdict == history_audit::Verdict::UnambiguousMismatch ? "unambiguous_mismatch"
                                    : "unsupported_by_conflicting_labels") << ',';
                    bool first = true;
                    for (const auto& alternative : labels.observations) {
                        if (alternative.codes == predicted) {
                            if (!first) {
                                diagnostics << '|';
                            }
                            diagnostics << date_text(alternative.start) << '/' << date_text(alternative.end);
                            first = false;
                        }
                    }
                    diagnostics << '\n';
                }
            }
            legacy_daily.add(legacy_predict(target, training, PredictionMode::CalendarDay), row.codes);
        }
    }
    require(tested_codes == table_set, "Holdout must exercise every one of the 52 slots");
    weekly.print("Forward holdout, reset weeks");
    daily.print("Forward holdout, all seven calendar days");
    legacy_weekly.print("Previous implementation, reset weeks");
    legacy_daily.print("Previous implementation, calendar days");
    require(legacy_weekly.correct == 97 && legacy_weekly.wrong == 2 && legacy_weekly.unresolved == 1
                && legacy_daily.correct == 645 && legacy_daily.wrong == 53 && legacy_daily.unresolved == 2,
            "Frozen previous implementation baseline changed");
    require(weekly.correct == 98 && weekly.wrong == 2 && weekly.unresolved == 0,
            "Reset prediction accuracy regression");
    require(wrong_dates == std::set<std::string>{"2025-09-17", "2025-09-23"},
            "Unexpected weekly mismatches");
    require(unresolved_dates.empty(), "Unexpected ambiguous week");
    require(daily.correct == 679 && daily.wrong == 16 && daily.unresolved == 5,
            "Daily prediction accuracy regression");
    std::set<std::string> expected_daily_wrong;
    for (unsigned day = 17; day <= 23; ++day) {
        expected_daily_wrong.insert("2025-09-17:" + date_text(date(2025, 9, day)));
    }
    for (unsigned day = 24; day <= 29; ++day) {
        expected_daily_wrong.insert("2025-09-23:" + date_text(date(2025, 9, day)));
    }
    for (unsigned day = 1; day <= 3; ++day) {
        expected_daily_wrong.insert("2026-03-28:" + date_text(date(2026, 4, day)));
    }
    require(daily_wrong_cases == expected_daily_wrong, "Unexpected daily disagreements");
    consistent_daily.print("Reference dates with one code tuple (not independently verified truth)");
    conflicting_daily.print("Reference dates with contradictory code tuples");
    std::cout << "Reference audit: " << reference_stats.distinct_dates << " distinct dates, "
              << reference_stats.conflicting_dates << " contradictory dates; at most "
              << reference_stats.maximum_single_answer_matches << "/700 labels can be satisfied by one answer per date\n";
    require(consistent_daily.total == 670 && consistent_daily.correct == 664
                && consistent_daily.wrong == 1 && consistent_daily.unresolved == 5
                && conflicting_daily.total == 30 && conflicting_daily.correct == 15
                && conflicting_daily.wrong == 15 && conflicting_daily.unresolved == 0,
            "Daily reference classification changed");
    require(conflict_supported_errors == 15 && conflict_unsupported_errors == 0
                && unambiguous_error_dates == std::set<std::string>{"2025-09-22"},
            "Unexpected remaining error attribution");
    if (diagnostic_path != nullptr) {
        diagnostics.flush();
        require(bool(diagnostics), "Error writing diagnostics");
    }

    // Rolling evaluation exercises earlier years too, always withholding target
    // and later years through the public default evidence policy.
    Accuracy rolling, legacy_rolling, development_days, legacy_development_days;
    for (const auto& row : archive.history()) {
        if (int(row.start.year()) >= 2022) {
            const auto prediction = archive.predict(row.start, reset());
            for (const auto& evidence : prediction.evidence) {
                for (const auto& sample : evidence.matches) {
                    require(sample.observed.end.year() < row.start.year(), "Rolling evaluation future leakage");
                }
            }
            rolling.add(prediction, row.codes);
            legacy_rolling.add(legacy_predict(row.start, archive.history(), PredictionMode::ResetWeek), row.codes);
            if (int(row.start.year()) <= 2024) {
                for (int offset = 0; offset < 7; ++offset) {
                    const Date target{sys_days{row.start} + days{offset}};
                    development_days.add(archive.predict(target), row.codes);
                    legacy_development_days.add(legacy_predict(target, archive.history(), PredictionMode::CalendarDay), row.codes);
                }
            }
            if (!matches(prediction, row.codes)) {
                std::cout << "  Rolling " << date_text(row.start) << ": "
                          << (prediction.codes() ? "mismatch" : "unresolved") << '\n';
            }
        }
    }
    rolling.print("Rolling past-years-only reset weeks");
    legacy_rolling.print("Previous implementation, rolling reset weeks");
    development_days.print("2022-2024 rolling calendar days");
    legacy_development_days.print("Previous implementation, 2022-2024 calendar days");
    require(legacy_rolling.correct == 248 && legacy_rolling.wrong == 6 && legacy_rolling.unresolved == 5,
            "Frozen rolling baseline changed");
    require(rolling.total == 259 && rolling.correct == 253 && rolling.wrong == 5 && rolling.unresolved == 1,
            "Rolling accuracy regression");
    require(development_days.correct > legacy_development_days.correct
                && development_days.wrong < legacy_development_days.wrong,
            "Improvement must also hold outside the 2025-2026 regression partition");

    // Sweep future Gregorian dates for API invariants, not claimed accuracy.
    std::size_t swept = 0;
    std::size_t uncovered = 0;
    for (sys_days day = sys_days{date(2027, 1, 1)}; day < sys_days{date(2037, 1, 1)}; day += days{1}) {
        for (auto mode : {PredictionMode::ResetWeek, PredictionMode::CalendarDay}) {
            const auto prediction = archive.predict(Date{day}, {mode});
            if (prediction.evidence.empty()) {
                ++uncovered;
                require(prediction.status == PredictionStatus::NoEvidence && prediction.candidates.empty(),
                        "Calendar gaps must be reported as no evidence");
            }
            std::size_t votes = 0;
            for (const auto& candidate : prediction.candidates) {
                require(table_set.contains(candidate.codes), "Prediction outside static table");
                votes += candidate.votes;
            }
            require(votes == prediction.voting_years, "Vote accounting");
            require(prediction.evidence.size() == prediction.voting_years + prediction.conflicting_years,
                    "Every year votes once or abstains");
            for (const auto& evidence : prediction.evidence) {
                for (const auto& match : evidence.matches) {
                    require(match.projected_start_day >= 0
                                && match.projected_start_day < (Date{day}.year().is_leap() ? 366 : 365),
                            "Projection outside the target calendar");
                }
            }
            if (prediction.codes()) {
                require(prediction.candidates.front().votes > prediction.voting_years / 2,
                        "Predicted answer lacks majority");
            }
            ++swept;
        }
    }
    std::cout << "Future calendar invariants: " << swept << " queries (not historical accuracy evidence)\n";
    std::cout << "  Queries without evidence: " << uncovered << '\n';
    require(swept == 7306 && uncovered == 18, "Future projection coverage changed");
}

} // namespace

int main(int argc, char* argv[])
{
    try {
        require(argc >= 2, "Usage: core_tests unit | history <csv> [diagnostics.csv]");
        if (std::string_view{argv[1]} == "unit") {
            unit_tests();
            model_tests();
            audit_tests();
        } else if (std::string_view{argv[1]} == "history" && (argc == 3 || argc == 4)) {
            history_tests(argv[2], argc == 4 ? argv[3] : nullptr);
        } else {
            throw std::runtime_error("Unknown test selection");
        }
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
