#include <lonedecrypt/core/expiry_predictor.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace lonedecrypt::core;
using namespace std::chrono;

namespace {

void require(bool condition, std::string_view message)
{
    if (!condition) throw std::runtime_error(std::string{message});
}

template<class F> void rejects(F action)
{
    try { action(); } catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("Expected invalid_argument");
}

UtcTime at(int y, unsigned m, unsigned d, int h = 0, int min = 0, int sec = 0)
{
    // MSVC uses 32-bit hours/minutes; promote to seconds before adding the clock.
    return UtcTime{sys_days{year{y} / month{m} / day{d}}} + hours{h} + minutes{min} + seconds{sec};
}

const LaunchCodes a{"00000001", "02000002", "00300003"};
const LaunchCodes b{"10000000", "20000000", "30000000"};
const LaunchCodes c{"40000000", "50000000", "60000000"};

bool matches(const TimePrediction& p, const LaunchCodes& codes)
{
    return p.codes() && *p.codes() == codes;
}

void confidence_tests()
{
    using enum ConfidenceTier;
    const std::array sample{CodeExpiry{at(2021, 7, 8), a}};
    const ExpiryPredictor predictor{sample};
    const auto start = at(2025, 7, 1);
    for (auto [elapsed, tier] : {std::pair{0, Low}, {43199, Low}, {43200, Medium},
                                 {86399, Medium}, {86400, High}, {604799, High}}) {
        const auto p = predictor.predict(start + seconds{elapsed});
        require(matches(p, a) && p.confidence && p.confidence->tier == tier
                    && p.confidence->hours_since_start == elapsed / 3600.0
                    && !p.confidence->historical_hit_rate, "Inclusive tier boundaries and custom archive");
    }
    require(!predictor.predict(start + days{7}).confidence, "No confidence in calendar gap");
    const std::array tie{sample[0], CodeExpiry{at(2025, 7, 8), b}};
    require(!ExpiryPredictor{tie}.predict(at(2029, 7, 3)).confidence, "No confidence for tied votes");

    // Winning ages [6, 8, 10] and [38] hours give two year medians of 8 and 38.
    // A losing year and a conflicted year must both be omitted.
    const std::array mixed{CodeExpiry{at(2021, 7, 9, 18), a}, CodeExpiry{at(2021, 7, 9, 16), a},
                           CodeExpiry{at(2021, 7, 9, 14), a}, CodeExpiry{at(2025, 7, 8, 10), a},
                           CodeExpiry{at(2029, 7, 10), b}, CodeExpiry{at(2033, 7, 10), a},
                           CodeExpiry{at(2033, 7, 10), b}};
    const auto p = ExpiryPredictor{mixed}.predict(at(2041, 7, 3));
    require(matches(p, a) && p.conflicting_years == 1 && p.confidence
                && p.confidence->hours_since_start == 23 && p.confidence->tier == Medium,
            "Year-balanced median of winning evidence");
}

void unit_tests()
{
    confidence_tests();
    require(at(9999, 12, 31, 23, 59, 59) == UtcTime{seconds{253402300799LL}}
                && at(10000, 1, 1) == UtcTime{seconds{253402300800LL}},
            "UTC construction preserves the supported year boundary without overflow");
    const ExpiryPredictor empty{{}};
    require(empty.predict(at(2025, 1, 1)).status == PredictionStatus::NoEvidence, "Empty archive");
    for (auto time : {UtcTime::min(), at(2018, 12, 31, 23, 59, 59), at(10000, 1, 1), UtcTime::max()}) {
        rejects([&] { (void)empty.predict(time); });
        const std::array records{CodeExpiry{time, a}};
        rejects([&] { (void)ExpiryPredictor{records}; });
    }
    (void)empty.predict(at(2019, 1, 1));
    (void)empty.predict(at(9999, 12, 31, 23, 59, 59));
    rejects([&] { (void)empty.predict(at(2025, 1, 1), static_cast<EvidencePolicy>(9)); });
    for (const auto* bad : {"1234567", "123456789", "1234567!"}) {
        const std::array records{CodeExpiry{at(2021, 7, 8), {bad, a.bravo, a.charlie}}};
        rejects([&] { (void)ExpiryPredictor{records}; });
    }

    std::vector records{CodeExpiry{at(2021, 7, 8, 10, 30), a}, {at(2021, 7, 15, 10, 30), b}};
    const ExpiryPredictor predictor{records};
    require(matches(predictor.predict(at(2025, 7, 1, 10, 30)), a), "Start inclusive");
    require(!predictor.predict(at(2025, 7, 1, 10, 29, 59)).codes(), "Do not fill preceding gap");
    require(matches(predictor.predict(at(2025, 7, 8, 10, 29, 59)), a), "One second before reset");
    require(matches(predictor.predict(at(2025, 7, 8, 10, 30)), b), "End exclusive at reset");
    require(!predictor.predict(at(2025, 7, 15, 10, 30)).codes(), "Do not extend expiry");
    require(!predictor.predict(at(2025, 7, 8)).reset_clock, "Sparse samples do not assert global clock");
    records[0].codes = c;
    require(matches(predictor.predict(at(2025, 7, 2)), a), "Own input data");

    // The API receives instants; the same instant expressed with different
    // fixed offsets must not change the answer (no machine timezone access).
    const auto utc = at(2025, 7, 8, 10, 30);
    const auto new_york = at(2025, 7, 8, 6, 30) + hours{4};
    const auto beijing = at(2025, 7, 8, 18, 30) - hours{8};
    require(utc == new_york && utc == beijing
                && matches(predictor.predict(new_york), b) && matches(predictor.predict(beijing), b),
            "Offset-equivalent queries");

    records = {{at(2021, 7, 8), a}, {at(2021, 7, 8), b}};
    auto conflict = ExpiryPredictor{records}.predict(at(2025, 7, 2));
    require(conflict.status == PredictionStatus::Ambiguous && conflict.conflicting_years == 1
                && conflict.voting_years == 0 && conflict.evidence[0].matches.size() == 2,
            "Conflicting source year abstains");
    records = {{at(2021, 7, 8), a}, {at(2022, 7, 8), a}, {at(2023, 7, 8), b}};
    records.insert(records.end(), 50, records.back());
    const ExpiryPredictor deduplicated{records};
    auto result = deduplicated.predict(at(2025, 7, 2));
    require(deduplicated.history().size() == 3 && matches(result, a) && result.voting_years == 3,
            "One vote per source year");
    std::reverse(records.begin(), records.end());
    require(matches(ExpiryPredictor{records}.predict(at(2025, 7, 2)), a), "Stable order");

    // A recent reset clock is learned across distinct tuples, independent of
    // the calendar phase. Translate the schedule to exclude date special cases.
    for (unsigned shift : {0u, 4u}) {
        records = {{at(2021, 7, 8 + shift, 16), a}, {at(2021, 7, 15 + shift, 16), b},
                   {at(2021, 7, 22 + shift, 16), c}, {at(2024, 7, 9 + shift), a},
                   {at(2024, 7, 16 + shift), b}, {at(2024, 7, 23 + shift), c}};
        const auto boundary = at(2025, 7, 9 + shift);
        auto learned = ExpiryPredictor{records}.predict(boundary - seconds{1});
        require(matches(learned, a) && learned.reset_clock && learned.reset_clock->year == 2024
                    && learned.reset_clock->utc_time_of_day == seconds{0}
                    && learned.reset_clock->supporting_codes == 3, "Learn recent midnight regime");
        require(matches(ExpiryPredictor{records}.predict(boundary), b), "Aligned clock boundary");
        require(learned.evidence[0].matches[0].observed.expires_at == at(2021, 7, 8 + shift, 16)
                    && learned.evidence[0].matches[0].estimated_end == boundary,
                "Keep original expiry distinct from estimated boundary");
        // Poison both phase fitting and recent clock with target/future records.
        records.insert(records.end(), {{at(2025, 5, 8, 8), a}, {at(2025, 5, 15, 8), b},
                                       {at(2025, 5, 22, 8), c}, {at(2026, 5, 8, 8), a},
                                       {at(2026, 5, 15, 8), b}, {at(2026, 5, 22, 8), c}});
        const auto isolated = ExpiryPredictor{records}.predict(boundary - seconds{1});
        require(matches(isolated, a) && isolated.reset_clock->year == 2024
                    && isolated.voting_years == learned.voting_years
                    && isolated.evidence[0].matches[0].estimated_end == boundary,
                "No target/future leakage into reset clock or alignment");
    }
    records = {{at(2024, 7, 8), a}, {at(2024, 7, 15, 8), b}, {at(2024, 7, 22, 16), c}};
    records.insert(records.end(), 50, records[0]);
    require(!ExpiryPredictor{records}.predict(at(2025, 7, 2)).reset_clock,
            "Duplicated code cannot manufacture majority clock");
    records = {{at(2024, 7, 8), a}, {at(2024, 7, 8, 1), a},
               {at(2024, 7, 15), b}, {at(2024, 7, 22, 8), c}};
    require(!ExpiryPredictor{records}.predict(at(2025, 7, 2)).reset_clock,
            "Conflicting clocks for one tuple abstain but remain in denominator");
    records = {{at(2021, 7, 9), a}, {at(2021, 7, 16), b}, {at(2021, 7, 23), c},
               {at(2024, 7, 8, 18), a}, {at(2024, 7, 15, 18), b}, {at(2024, 7, 22, 18), c}};
    auto evening = ExpiryPredictor{records}.predict(at(2025, 7, 8, 17, 59, 59));
    require(matches(evening, a) && evening.reset_clock->utc_time_of_day == hours{18}
                && evening.evidence[0].matches[0].estimated_end == at(2025, 7, 8, 18)
                && matches(ExpiryPredictor{records}.predict(at(2025, 7, 8, 18)), b),
            "Learn non-midnight clock and align to preceding day when closer");
    for (auto [recent_hour, old_hour] : {std::pair{0, 12}, std::pair{18, 6}}) {
        records = {{at(2021, 7, 8, old_hour), a}, {at(2024, 7, 9, recent_hour), a},
                   {at(2024, 7, 16, recent_hour), b}, {at(2024, 7, 23, recent_hour), c}};
        const auto tie = ExpiryPredictor{records}.predict(at(2025, 7, 8, old_hour) - seconds{1});
        require(matches(tie, a) && tie.evidence[0].matches[0].estimated_end == at(2025, 7, 8, old_hour),
                "Half-day alignment tie preserves observed clock");
    }
    records = {{at(2021, 7, 8), a}, {at(2022, 7, 8), b}};
    require(ExpiryPredictor{records}.predict(at(2025, 7, 2)).status == PredictionStatus::Ambiguous,
            "Equal year votes cannot choose a code");
    const ExpiryPredictor future_only{std::span{records}.first(1)};
    require(matches(future_only.predict(at(2020, 7, 2), EvidencePolicy::OtherYears), a)
                && !future_only.predict(at(2020, 7, 2)).codes(),
            "Future evidence requires explicit OtherYears policy");

    const std::array cross_year{CodeExpiry{at(2023, 1, 5), a}};
    require(matches(ExpiryPredictor{cross_year}.predict(at(2025, 1, 4, 23, 59, 59)), a), "Year wrap");
    require(!ExpiryPredictor{cross_year}.predict(at(2025, 1, 5)).codes(), "Wrapped end exclusive");
    require(!ExpiryPredictor{cross_year}.predict(at(2023, 1, 1), EvidencePolicy::OtherYears).codes(),
            "Exclude expiry observed in the target year even with prior-year nominal start");
    const std::array leap{CodeExpiry{at(2025, 1, 7, 18), a}};
    require(matches(ExpiryPredictor{leap}.predict(at(2026, 1, 7, 17, 59, 59)), a),
            "Keep intraday clock on folded leap-year Dec 31");
    require(!ExpiryPredictor{leap}.predict(at(2026, 1, 7, 18)).codes(), "Folded boundary");
    records = {{at(2021, 7, 8), a}, {at(2022, 7, 8), a}, {at(2023, 8, 8), a}};
    const auto filtered = ExpiryPredictor{records}.predict(at(2025, 7, 2));
    require(matches(filtered, a) && filtered.excluded_samples.size() == 1
                && filtered.excluded_samples[0] == records[2], "Outlier retains original UTC provenance");
    records = {{at(2021, 7, 8), a}, {at(2022, 7, 8, 0, 0, 1), a}};
    const ExpiryPredictor fractional{records};
    require(matches(fractional.predict(at(2024, 7, 7)), a), "Fractional-second phase projection");
    const auto rounded = fractional.predict(at(2024, 7, 7));
    require(rounded.evidence[0].matches[0].estimated_end == at(2024, 7, 7, 0, 0, 1),
            "Round estimated half-second to nearest second");
    std::cout << "Expiry unit checks passed: instants, boundaries, clock learning, votes and isolation\n";
}

Date parse_date(const std::string& s)
{
    require(s.size() == 10 && s[4] == '-' && s[7] == '-', "Invalid date format");
    const Date result{year{std::stoi(s.substr(0, 4))}, month{unsigned(std::stoi(s.substr(5, 2)))},
                      day{unsigned(std::stoi(s.substr(8, 2)))}};
    require(result.ok(), "Invalid fixture date");
    return result;
}

UtcTime parse_time(const std::string& s)
{
    require(s.size() == 20 && s[10] == 'T' && s[13] == ':' && s[16] == ':' && s[19] == 'Z',
            "Expected UTC timestamp");
    const auto h = std::stoi(s.substr(11, 2)), m = std::stoi(s.substr(14, 2)), sec = std::stoi(s.substr(17, 2));
    require(h >= 0 && h < 24 && m >= 0 && m < 60 && sec >= 0 && sec < 60, "Invalid clock");
    return UtcTime{sys_days{parse_date(s.substr(0, 10))}} + hours{h} + minutes{m} + seconds{sec};
}

std::string timestamp(UtcTime time)
{
    const Date date{floor<days>(time)};
    const hh_mm_ss clock{time - floor<days>(time)};
    std::ostringstream out;
    out << std::setfill('0') << std::setw(4) << int(date.year()) << '-' << std::setw(2)
        << unsigned(date.month()) << '-' << std::setw(2) << unsigned(date.day()) << 'T'
        << std::setw(2) << clock.hours().count() << ':' << std::setw(2) << clock.minutes().count()
        << ':' << std::setw(2) << clock.seconds().count() << 'Z';
    return out.str();
}

struct Reference {
    HistoricalWeek original;
    UtcTime latest_start;
    UtcTime end;
    auto operator<=>(const Reference&) const = default;
};

std::vector<Reference> read_fixture(const char* path)
{
    std::ifstream in{path};
    require(bool(in), "Cannot open UTC fixture");
    std::string line;
    std::getline(in, line);
    require(line == "source_start_date,source_end_date,alpha,bravo,charlie,latest_start_utc,end_utc",
            "Unexpected UTC fixture header");
    std::vector<Reference> result;
    while (std::getline(in, line)) {
        std::istringstream stream{line};
        std::vector<std::string> fields;
        std::string value;
        while (std::getline(stream, value, ',')) fields.push_back(value);
        require(fields.size() == 7, "Malformed UTC row");
        result.push_back({{parse_date(fields[0]), parse_date(fields[1]), {fields[2], fields[3], fields[4]}},
                          parse_time(fields[5]), parse_time(fields[6])});
        require(result.back().latest_start < result.back().end, "Empty reference interval");
    }
    require(in.eof() && result.size() == 319, "Raw fixture count/read error");
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

struct Stats {
    int correct = 0, wrong = 0, unresolved = 0;
    auto operator<=>(const Stats&) const = default;
    void add(const LaunchCodes* answer, const LaunchCodes& expected)
    {
        if (!answer) ++unresolved;
        else if (*answer == expected) ++correct;
        else ++wrong;
    }
    void print(std::string_view name) const
    {
        std::cout << name << ": " << correct << " correct, " << wrong << " wrong, " << unresolved
                  << " unresolved / " << correct + wrong + unresolved << '\n';
    }
};

void check_confidence_calibration(const std::vector<Reference>& rows, const ExpiryPredictor& archive)
{
    // Independent replay of the six-hour research grid. Track the latest label
    // expiry even for abstentions so an unfinished week cannot enter calibration.
    std::map<UtcTime, std::map<LaunchCodes, UtcTime>> labels;
    for (const auto& row : rows) {
        for (UtcTime t = floor<days>(row.latest_start); t < row.end; t += hours{6}) {
            if (t < row.latest_start) continue;
            auto& known = labels[t][row.original.codes];
            known = std::max(known, row.end);
        }
    }
    struct Week {
        UtcTime known{};
        std::map<ConfidenceTier, Stats> tiers;
    };
    std::map<sys_days, Week> weeks;
    for (const auto& [t, observed] : labels) {
        if (t < at(2022, 1, 3) || observed.size() != 1) continue;
        const auto day = floor<days>(t);
        auto& week = weeks[day - days{weekday{day}.iso_encoding() - 1}];
        const auto& [truth, known] = *observed.begin();
        week.known = std::max(week.known, known);
        const auto p = archive.predict(t);
        require(p.confidence.has_value() == (p.codes() != nullptr), "Confidence follows original answer");
        if (p.confidence) week.tiers[p.confidence->tier].add(p.codes(), truth);
    }
    const std::array cutoffs{at(2022, 1, 3), at(2023, 1, 2), at(2024, 1, 1), at(2024, 12, 30),
                             at(2025, 12, 29), at(2026, 11, 28)};
    for (std::size_t i = 1; i < cutoffs.size(); ++i) {
        const auto cutoff = cutoffs[i];
        const int source_year = 2021 + static_cast<int>(i);
        std::map<ConfidenceTier, std::vector<double>> weekly_rates;
        for (const auto& [monday, week] : weeks) {
            if (monday < cutoffs[i - 1] || week.known >= cutoff) continue;
            for (const auto& [tier, stats] : week.tiers) {
                weekly_rates[tier].push_back(double(stats.correct) / (stats.correct + stats.wrong));
            }
        }
        std::set<ConfidenceTier> checked;
        for (auto t = cutoff; t < cutoff + days{21} && checked.size() < 3; t += hours{6}) {
            const auto p = archive.predict(t);
            if (!p.confidence || !checked.insert(p.confidence->tier).second) continue;
            const auto& rates = weekly_rates.at(p.confidence->tier);
            double hits = 0.5;
            for (double rate : rates) hits += rate;
            const auto& ref = p.confidence->historical_hit_rate;
            require(ref && ref->iso_year == source_year && ref->weeks == rates.size()
                        && std::abs(ref->percent - 100 * hits / (rates.size() + 1)) < 1e-9,
                    "Bundled historical rate matches equal-week replay at its cutoff");
        }
        require(checked.size() == 3, "All three reference tiers verified");
    }
    const auto early = archive.predict(at(2022, 7, 4, 12));
    const auto diagnostic = archive.predict(at(2027, 7, 4, 12), EvidencePolicy::OtherYears);
    require(early.confidence && !early.confidence->historical_hit_rate
                && diagnostic.confidence && !diagnostic.confidence->historical_hit_rate,
            "Reference requires a prior calibration period and the calibrated evidence policy");
}

void history_tests(const char* path, const char* output)
{
    const auto rows = read_fixture(path);
    require(rows.size() == 315, "UTC deduplication changed");
    std::vector<CodeExpiry> all, training;
    std::vector<HistoricalWeek> legacy_training;
    std::vector<Reference> holdout;
    for (const auto& row : rows) {
        const CodeExpiry expiry{row.end, row.original.codes};
        all.push_back(expiry);
        if (row.original.start.year() < year{2025}) {
            if (row.end < at(2025, 1, 1)) {
                training.push_back(expiry);
                legacy_training.push_back(row.original);
            }
        } else {
            holdout.push_back(row);
        }
    }
    require(training.size() == 214 && holdout.size() == 100, "UTC partition changed");
    std::set<LaunchCodes> training_codes, holdout_codes;
    for (const auto& row : training) training_codes.insert(row.codes);
    for (const auto& row : holdout) holdout_codes.insert(row.original.codes);
    require(training_codes.size() == 52 && training_codes == holdout_codes, "All 52 tuples exercised");
    const ExpiryPredictor archive{all}, predictor{training};
    check_confidence_calibration(rows, archive);
    require(std::equal(archive.history().begin(), archive.history().end(),
                       bundled_expiries().begin(), bundled_expiries().end()), "Bundled UTC fixture mismatch");
    const CalendarPredictor legacy{legacy_training};
    // First index holdout labels solely for diagnostics, never for model fitting.
    std::map<UtcTime, std::map<LaunchCodes, int>> labels;
    for (const auto& row : holdout) {
        for (UtcTime time = floor<days>(row.latest_start); time < row.end; time += hours{6}) {
            if (time >= row.latest_start) ++labels[time][row.original.codes];
        }
    }
    std::map<UtcTime, TimePrediction> predictions;
    std::map<Date, Prediction> old_predictions;
    std::ofstream report;
    if (output) {
        report.open(output);
        require(bool(report), "Cannot create UTC diagnostic CSV");
        report << "query_utc,reference_end_utc,expected_alpha,expected_bravo,expected_charlie,"
                  "predicted_alpha,predicted_bravo,predicted_charlie,classification\n";
    }
    Stats noon, old_noon, grid, old_grid, consistent, conflicting;
    int supported_mismatches = 0, unsupported_mismatches = 0;
    for (const auto& row : holdout) {
        for (UtcTime time = floor<days>(row.latest_start); time < row.end; time += hours{6}) {
            if (time < row.latest_start) continue;
            auto [it, added] = predictions.try_emplace(time);
            if (added) it->second = predictor.predict(time);
            const auto& prediction = it->second;
            for (const auto& evidence : prediction.evidence) {
                for (const auto& match : evidence.matches) {
                    require(match.observed.expires_at < at(2025, 1, 1), "Holdout time evidence leaked");
                    require(match.estimated_start <= time && time < match.estimated_end,
                            "Returned interval does not contain query");
                }
            }
            require(!prediction.reset_clock || prediction.reset_clock->year < 2025, "Clock fit leaked");
            const auto clock = time - floor<days>(time);
            // For this New York snapshot, 00:00 UTC is the preceding local
            // date; 06/12/18 UTC are the same local date under both EST and EDT.
            const Date source_date{floor<days>(time) - (clock == seconds{0} ? days{1} : days{0})};
            auto [old, new_date] = old_predictions.try_emplace(source_date);
            if (new_date) old->second = legacy.predict(source_date);
            const auto* answer = prediction.codes();
            const auto& expected = row.original.codes;
            grid.add(answer, expected);
            old_grid.add(old->second.codes(), expected);
            if (clock == hours{12}) {
                noon.add(answer, expected);
                old_noon.add(old->second.codes(), expected);
            }
            const auto& reference = labels.at(time);
            (reference.size() == 1 ? consistent : conflicting).add(answer, expected);
            std::string_view verdict = "match";
            if (!answer) verdict = "unresolved";
            else if (*answer != expected) {
                if (reference.contains(*answer)) { ++supported_mismatches; verdict = "conflicting_labels"; }
                else { ++unsupported_mismatches; verdict = "unsupported_mismatch"; }
            }
            if (output && verdict != "match") {
                report << timestamp(time) << ',' << timestamp(row.end) << ',' << expected.alpha << ','
                       << expected.bravo << ',' << expected.charlie << ',';
                if (answer) report << answer->alpha << ',' << answer->bravo << ',' << answer->charlie;
                else report << ",,";
                report << ',' << verdict << '\n';
            }
        }
    }
    noon.print("UTC noon (conservative archive interiors)");
    old_noon.print("Date-only predictor at same noon instants");
    grid.print("UTC six-hour grid");
    old_grid.print("Date-only predictor at same grid instants");
    consistent.print("UTC grid with single reference tuple");
    conflicting.print("UTC grid with conflicting reference tuples");
    std::cout << "UTC distinct instants: " << labels.size() << "; supported/unsupported mismatches: "
              << supported_mismatches << '/' << unsupported_mismatches << '\n';
    require(noon == Stats{680, 15, 4} && old_noon == Stats{584, 111, 4}, "UTC noon regression");
    require(grid == Stats{2622, 62, 15} && old_grid == Stats{2335, 350, 14}, "UTC grid regression");
    require(consistent == Stats{2569, 9, 15} && conflicting == Stats{53, 53, 0}, "UTC label audit regression");
    require(labels.size() == 2646 && supported_mismatches == 53 && unsupported_mismatches == 9,
            "UTC conflict classification/denominator changed");
    const LaunchCodes september{"24040350", "48194248", "07822996"};
    for (int hour : {0, 6, 12, 18, 23}) {
        require(matches(predictor.predict(at(2025, 9, 22, hour)), september), "September 22 regression");
    }
    // The revised incident schedule is external corroboration, not a model input.
    // Do not turn the anonymous reset report into an exact all-server oracle.
    if (output) { report.flush(); require(bool(report), "Error writing UTC diagnostics"); }

    std::vector<HistoricalWeek> old_archive;
    for (const auto& row : rows) old_archive.push_back(row.original);
    const CalendarPredictor rolling_legacy{old_archive};
    Stats rolling, old_rolling;
    for (const auto& row : rows) {
        if (row.original.start.year() < year{2022} || row.original.start.year() >= year{2025}) continue;
        for (UtcTime time = floor<days>(row.latest_start) + hours{12}; time < row.end; time += days{1}) {
            if (time < row.latest_start || time >= at(2025, 1, 1)) continue;
            const auto prediction = archive.predict(time);
            for (const auto& evidence : prediction.evidence) {
                for (const auto& match : evidence.matches) {
                    require(Date{floor<days>(match.observed.expires_at)}.year() < Date{floor<days>(time)}.year(),
                            "Rolling UTC evidence leaked");
                }
            }
            rolling.add(prediction.codes(), row.original.codes);
            old_rolling.add(rolling_legacy.predict(Date{floor<days>(time)}).codes(), row.original.codes);
        }
    }
    rolling.print("Rolling UTC noon 2022-2024");
    old_rolling.print("Date-only predictor at same rolling noon instants");
    require(rolling == Stats{1000, 91, 16} && old_rolling == Stats{886, 203, 18}, "Rolling UTC noon regression");
}

} // namespace

int main(int argc, char* argv[])
{
    try {
        if (argc == 2 && std::string_view{argv[1]} == "unit") unit_tests();
        else if ((argc == 3 || argc == 4) && std::string_view{argv[1]} == "history")
            history_tests(argv[2], argc == 4 ? argv[3] : nullptr);
        else throw std::runtime_error("Usage: expiry_tests unit | history <utc.csv> [diagnostics.csv]");
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
