#pragma once

#include <lonedecrypt/core/calendar_predictor.hpp>

#include <algorithm>
#include <map>
#include <stdexcept>

namespace history_audit {

using namespace lonedecrypt::core;

struct DayReference {
    // Counts preserve the original labeled cases. Multiple observations with
    // the same code do not constitute a contradiction.
    std::map<LaunchCodes, std::size_t> labels;
    std::vector<HistoricalWeek> observations;
};

using ReferenceIndex = std::map<Date, DayReference>;

inline ReferenceIndex index_intervals(std::span<const HistoricalWeek> history)
{
    using namespace std::chrono;
    ReferenceIndex result;
    for (const auto& week : history) {
        for (auto day = sys_days{week.start}; day < sys_days{week.end}; day += days{1}) {
            auto& reference = result[Date{day}];
            ++reference.labels[week.codes];
            reference.observations.push_back(week);
        }
    }
    return result;
}

struct ReferenceSummary {
    std::size_t labeled_cases = 0;
    std::size_t distinct_dates = 0;
    std::size_t conflicting_dates = 0;
    std::size_t conflicting_cases = 0;
    // An oracle choosing the most frequent label per date could satisfy at most
    // this many cases. This is a dataset bound, not a claim about the game.
    std::size_t maximum_single_answer_matches = 0;
};

inline ReferenceSummary summarize(const ReferenceIndex& index)
{
    ReferenceSummary result;
    result.distinct_dates = index.size();
    for (const auto& [date, reference] : index) {
        std::size_t total = 0;
        std::size_t maximum = 0;
        for (const auto& [codes, count] : reference.labels) {
            total += count;
            maximum = std::max(maximum, count);
        }
        result.labeled_cases += total;
        result.maximum_single_answer_matches += maximum;
        if (reference.labels.size() > 1) {
            ++result.conflicting_dates;
            result.conflicting_cases += total;
        }
    }
    return result;
}

enum class Verdict {
    Match,
    Unresolved,
    // A different label for the same date supports the prediction. This does
    // not establish which label was actually accepted by a game server.
    ConflictingLabels,
    UnsupportedByConflictingLabels,
    UnambiguousMismatch
};

inline Verdict assess(const DayReference& reference, const LaunchCodes& expected,
                      const LaunchCodes* predicted)
{
    if (!reference.labels.contains(expected)) {
        throw std::invalid_argument("Expected code is absent from this date's reference labels");
    }
    if (predicted == nullptr) {
        return Verdict::Unresolved;
    }
    if (*predicted == expected) {
        return Verdict::Match;
    }
    if (reference.labels.size() == 1) {
        return Verdict::UnambiguousMismatch;
    }
    return reference.labels.contains(*predicted)
        ? Verdict::ConflictingLabels : Verdict::UnsupportedByConflictingLabels;
}

} // namespace history_audit
