#include <lonedecrypt/core/expiry_predictor.hpp>
#include "calendar_model.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>

namespace lonedecrypt::core {
namespace {

void validate_time(UtcTime time)
{
    using namespace std::chrono;
    if (time < sys_days{year{2019} / January / 1}
        || time >= sys_days{year{10000} / January / 1}) {
        throw std::invalid_argument("UTC instant must be within calendar years 2019..9999");
    }
}

bool valid_code(const std::string& code)
{
    return code.size() == 8 && std::all_of(code.begin(), code.end(), [](char ch) {
        return ch >= '0' && ch <= '9';
    });
}

std::optional<ResetClockEvidence> reset_clock(std::span<const CodeExpiry> eligible)
{
    using namespace std::chrono;
    std::map<int, std::map<LaunchCodes, std::set<seconds>>> clocks;
    for (const auto& entry : eligible) {
        const auto day = floor<days>(entry.expires_at);
        clocks[int(Date{day}.year())][entry.codes].insert(entry.expires_at - day);
    }
    if (clocks.empty() || clocks.rbegin()->second.size() < 3) {
        return std::nullopt;
    }
    const auto& [year, codes] = *clocks.rbegin();
    std::map<seconds, std::size_t> votes;
    for (const auto& [code, observations] : codes) {
        if (observations.size() == 1) {
            ++votes[*observations.begin()];
        }
    }
    for (const auto& [clock, count] : votes) {
        if (count > codes.size() / 2) {
            return ResetClockEvidence{year, clock, count, codes.size()};
        }
    }
    return std::nullopt;
}

UtcTime align_clock(UtcTime observed, std::chrono::seconds clock)
{
    using namespace std::chrono;
    auto aligned = floor<days>(observed) + clock;
    const auto delta = observed - aligned;
    // A 12-hour tie has no preferred day: retain the original observation.
    if (delta == hours{12} || delta == -hours{12}) {
        return observed;
    }
    if (delta > hours{12}) {
        aligned += days{1};
    } else if (delta < -hours{12}) {
        aligned -= days{1};
    }
    return aligned;
}

} // namespace

const LaunchCodes* TimePrediction::codes() const noexcept
{
    return status == PredictionStatus::Predicted && !candidates.empty()
        ? &candidates.front().codes : nullptr;
}

ExpiryPredictor::ExpiryPredictor(std::span<const CodeExpiry> history)
    : history_(history.begin(), history.end())
{
    for (const auto& entry : history_) {
        validate_time(entry.expires_at);
        if (!valid_code(entry.codes.alpha) || !valid_code(entry.codes.bravo)
            || !valid_code(entry.codes.charlie)) {
            throw std::invalid_argument("Launch codes must contain exactly eight ASCII digits");
        }
    }
    std::sort(history_.begin(), history_.end());
    history_.erase(std::unique(history_.begin(), history_.end()), history_.end());
}

std::span<const CodeExpiry> ExpiryPredictor::history() const noexcept
{
    return history_;
}

TimePrediction ExpiryPredictor::predict(UtcTime target, EvidencePolicy policy) const
{
    using namespace std::chrono;
    validate_time(target);
    if (policy != EvidencePolicy::PastYearsOnly && policy != EvidencePolicy::OtherYears) {
        throw std::invalid_argument("Invalid evidence policy");
    }
    const Date date{floor<days>(target)};
    const auto year_start = sys_days{date.year() / January / 1};
    const auto year_duration = days{detail::year_length(date)};
    // Isolation precedes every learned quantity, including the recent clock.
    std::vector<CodeExpiry> eligible;
    for (const auto& entry : history_) {
        const auto source_year = Date{floor<days>(entry.expires_at - days{7})}.year();
        const auto end_year = Date{floor<days>(entry.expires_at)}.year();
        if (source_year == date.year() || end_year == date.year()
            || (policy == EvidencePolicy::PastYearsOnly && end_year >= date.year())) {
            continue;
        }
        eligible.push_back(entry);
    }
    TimePrediction result{target, PredictionStatus::NoEvidence, {}, {}, {}, 0, 0, reset_clock(eligible)};
    std::vector<HistoricalWeek> nominal_weeks;
    std::vector<double> fractions;
    for (const auto& entry : eligible) {
        // Model coordinates only. Align obsolete/noisy publication clocks to
        // the learned recent clock; preserve the actual observation in evidence.
        const auto end = result.reset_clock
            ? align_clock(entry.expires_at, result.reset_clock->utc_time_of_day) : entry.expires_at;
        const auto start = end - days{7};
        const auto day = floor<days>(start);
        nominal_weeks.push_back({Date{day}, Date{floor<days>(entry.expires_at)}, entry.codes});
        fractions.push_back(duration<double, days::period>{start - day}.count());
    }
    const auto model = detail::project_calendar(nominal_weeks, date, policy, fractions);
    for (const auto index : model.excluded_indices) {
        result.excluded_samples.push_back(eligible[index]);
    }
    std::map<int, ExpiryYearEvidence> by_year;
    for (const auto& projection : model.projections) {
        // Calendar fractions can put an exact half-second a few nanoseconds
        // below its mathematical value. Clear that roundoff before rounding;
        // second-precision inputs and median arithmetic have much coarser steps.
        auto start = year_start + seconds{std::llround(projection.start_day * 86400 + 1e-6)};
        // Choose the occurrence on the target year's circular calendar that
        // could contain this query, including cycles spanning New Year.
        if (start > target) {
            start -= year_duration;
        }
        const auto end = start + days{7};
        if (target >= end) {
            continue;
        }
        const auto index = projection.source_index;
        const int source_year = int(nominal_weeks[index].start.year());
        auto& evidence = by_year[source_year];
        evidence.year = source_year;
        evidence.matches.push_back({eligible[index], start, end, projection.phase_matched});
    }
    std::map<LaunchCodes, std::size_t> votes;
    for (auto& [year, evidence] : by_year) {
        const auto& first = evidence.matches.front().observed.codes;
        evidence.conflicted = std::any_of(evidence.matches.begin(), evidence.matches.end(),
            [&](const auto& match) { return match.observed.codes != first; });
        if (evidence.conflicted) {
            ++result.conflicting_years;
        } else {
            ++votes[first];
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
