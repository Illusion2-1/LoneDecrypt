#pragma once

#include <lonedecrypt/core/calendar_predictor.hpp>

namespace lonedecrypt::core::detail {

struct CalendarModel {
    std::vector<CalendarMatch> projections;
    std::vector<HistoricalWeek> excluded_samples;
};

// Learn date alignment from eligible samples only; no bundled table or clock access.
[[nodiscard]] CalendarModel project_calendar(std::span<const HistoricalWeek> history,
                                             Date target, EvidencePolicy policy);

[[nodiscard]] int day_of_year(Date date);
[[nodiscard]] int year_length(Date date);

} // namespace lonedecrypt::core::detail
