#include <lonedecrypt/core/calendar_predictor.hpp>
#include "calendar_model.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <stdexcept>
#include <utility>

namespace lonedecrypt::core {
namespace {

bool valid_date(Date date)
{
    return date.ok() && int(date.year()) >= 2019 && int(date.year()) <= 9999;
}

bool valid_code(const std::string& code)
{
    return code.size() == 8 && std::all_of(code.begin(), code.end(), [](char ch) {
        return ch >= '0' && ch <= '9';
    });
}

} // namespace

const LaunchCodes* Prediction::codes() const noexcept
{
    return status == PredictionStatus::Predicted && !candidates.empty()
        ? &candidates.front().codes : nullptr;
}

CalendarPredictor::CalendarPredictor(std::span<const HistoricalWeek> history)
    : history_(history.begin(), history.end())
{
    using namespace std::chrono;
    for (const auto& week : history_) {
        if (!valid_date(week.start) || !valid_date(week.end)) {
            throw std::invalid_argument("History dates must be valid and within 2019..9999");
        }
        if (sys_days{week.end} - sys_days{week.start} != days{7}) {
            throw std::invalid_argument("History intervals must span exactly seven days");
        }
        if (!valid_code(week.codes.alpha) || !valid_code(week.codes.bravo)
            || !valid_code(week.codes.charlie)) {
            throw std::invalid_argument("Launch codes must contain exactly eight ASCII digits");
        }
    }
    std::sort(history_.begin(), history_.end());
    history_.erase(std::unique(history_.begin(), history_.end()), history_.end());
}

std::span<const HistoricalWeek> CalendarPredictor::history() const noexcept
{
    return history_;
}

Prediction CalendarPredictor::predict(Date target, PredictionOptions options) const
{
    if (!valid_date(target)) {
        throw std::invalid_argument("Target must be a valid calendar date within 2019..9999");
    }
    if (options.tolerance_days < 0 || options.tolerance_days > 3
        || (options.mode != PredictionMode::ResetWeek && options.mode != PredictionMode::CalendarDay)
        || (options.evidence != EvidencePolicy::PastYearsOnly && options.evidence != EvidencePolicy::OtherYears)) {
        throw std::invalid_argument("Invalid prediction options");
    }

    Prediction result{target, options.mode, PredictionStatus::NoEvidence, {}, {}, 0, 0, {}};
    auto model = detail::project_calendar(history_, target, options.evidence);
    for (const auto index : model.excluded_indices) {
        result.excluded_samples.push_back(history_[index]);
    }
    const double position = detail::day_of_year(target);
    const double length = detail::year_length(target);
    std::map<int, double> best_distances;
    std::map<int, YearEvidence> by_year;

    for (const auto& projection : model.projections) {
        const auto& week = history_[projection.source_index];
        const int source_year = int(week.start.year());
        const double start = projection.start_day;
        if (options.mode == PredictionMode::CalendarDay) {
            if (std::fmod(position - start + length, length) >= 7) {
                continue;
            }
        } else {
            const double delta = std::abs(start - position);
            const double distance = std::min(delta, length - delta);
            if (distance > options.tolerance_days) {
                continue;
            }
            auto [best, inserted] = best_distances.try_emplace(source_year, distance);
            if (!inserted && distance > best->second) {
                continue;
            }
            if (!inserted && distance < best->second) {
                by_year.erase(source_year);
                best->second = distance;
            }
        }
        auto& evidence = by_year[source_year];
        evidence.year = source_year;
        evidence.matches.push_back({week, start, projection.phase_matched});
    }

    std::map<LaunchCodes, std::size_t> votes;
    for (auto& [year, evidence] : by_year) {
        const auto& first = evidence.matches.front().observed.codes;
        evidence.conflicted = std::any_of(evidence.matches.begin(), evidence.matches.end(),
                                         [&](const auto& match) { return match.observed.codes != first; });
        if (evidence.conflicted) {
            ++result.conflicting_years;
        } else {
            ++votes[first]; // At most one vote per source year, including duplicates.
            ++result.voting_years;
        }
        result.evidence.push_back(std::move(evidence));
    }
    for (const auto& [codes, count] : votes) {
        result.candidates.push_back({codes, count});
    }
    std::sort(result.candidates.begin(), result.candidates.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.votes != rhs.votes ? lhs.votes > rhs.votes : lhs.codes < rhs.codes;
    });
    if (!result.evidence.empty()) {
        result.status = !result.candidates.empty()
                && result.candidates.front().votes > result.voting_years / 2
            ? PredictionStatus::Predicted : PredictionStatus::Ambiguous;
    }
    return result;
}

} // namespace lonedecrypt::core
