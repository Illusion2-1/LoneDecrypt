#include "calendar_model.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace lonedecrypt::core::detail {

double median(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    const auto middle = values.size() / 2;
    return values.size() % 2 ? values[middle] : (values[middle - 1] + values[middle]) / 2;
}

namespace {

// Leap position within the current/prior three years; unlike year % 4 this also
// distinguishes non-leap centuries. It is a calendar covariate, not a game rule.
unsigned calendar_phase(std::chrono::year year)
{
    unsigned phase = 0;
    for (int offset = 0; offset < 4; ++offset) {
        phase |= static_cast<unsigned>((year - std::chrono::years{offset}).is_leap()) << offset;
    }
    return phase;
}

double wrap(double position)
{
    return position - 366 * std::floor(position / 366);
}

double year_median(const std::map<int, std::vector<double>>& years)
{
    std::vector<double> centers;
    for (const auto& [year, positions] : years) {
        centers.push_back(median(positions));
    }
    return median(std::move(centers));
}

} // namespace

int day_of_year(Date date)
{
    using namespace std::chrono;
    return int((sys_days{date} - sys_days{date.year() / January / 1}).count());
}

int year_length(Date date)
{
    return date.year().is_leap() ? 366 : 365;
}

CalendarModel project_calendar(std::span<const HistoricalWeek> history, Date target,
                               EvidencePolicy policy, std::span<const double> start_fractions)
{
    std::map<LaunchCodes, std::vector<const HistoricalWeek*>> by_code;
    for (const auto& week : history) {
        if (week.start.year() == target.year()
            || (policy == EvidencePolicy::PastYearsOnly && week.end.year() >= target.year())) {
            continue;
        }
        by_code[week.codes].push_back(&week);
    }

    CalendarModel result;
    for (const auto& [code, samples] : by_code) {
        // Unwrap around one observation so a Dec/Jan cluster has a winter median.
        const double anchor = day_of_year(samples.front()->start);
        const auto position = [&](const HistoricalWeek* sample) {
            const auto index = static_cast<std::size_t>(sample - history.data());
            const double fraction = start_fractions.empty() ? 0 : start_fractions[index];
            return wrap(day_of_year(sample->start) + fraction - anchor + 183) - 183;
        };
        std::map<int, std::vector<double>> years;
        for (const auto* sample : samples) {
            years[int(sample->start.year())].push_back(position(sample));
        }
        const double center = year_median(years);
        const bool can_filter = years.size() >= 3;
        std::vector<const HistoricalWeek*> retained;
        years.clear();
        for (const auto* sample : samples) {
            const double day = position(sample);
            // A shift beyond three days is suspect in a seven-day cycle.
            // Equal weight per year prevents duplicate publications dominating.
            if (can_filter && std::abs(day - center) > 3) {
                result.excluded_indices.push_back(static_cast<std::size_t>(sample - history.data()));
            } else {
                retained.push_back(sample);
                years[int(sample->start.year())].push_back(day);
            }
        }
        if (retained.empty()) {
            continue;
        }

        std::map<unsigned, std::vector<double>> phases;
        for (const auto& [year, positions] : years) {
            phases[calendar_phase(std::chrono::year{year})].push_back(median(positions));
        }
        const auto target_phase = phases.find(calendar_phase(target.year()));
        const bool phase_matched = target_phase != phases.end();
        const double target_center = phase_matched ? median(target_phase->second) : year_median(years);
        for (const auto* sample : retained) {
            const double source_center = median(phases.at(calendar_phase(sample->start.year())));
            const double projected = wrap(anchor + position(sample) + target_center - source_center);
            const double last_day = year_length(target) - 1;
            // Keep the date API's original end-of-year clamp. With explicit
            // clock fractions, fold the day while preserving time of day.
            const double day = start_fractions.empty() ? std::min(projected, last_day)
                : std::min(std::floor(projected), last_day) + projected - std::floor(projected);
            result.projections.push_back({static_cast<std::size_t>(sample - history.data()),
                                          day, phase_matched});
        }
    }
    std::sort(result.projections.begin(), result.projections.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.source_index < rhs.source_index;
    });
    std::sort(result.excluded_indices.begin(), result.excluded_indices.end());
    return result;
}

} // namespace lonedecrypt::core::detail
