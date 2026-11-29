#pragma once

#include <lonedecrypt/core/calendar_predictor.hpp>

namespace lonedecrypt::core::detail {

// Arithmetic median of a nonempty sample.
[[nodiscard]] double median(std::vector<double> values);

struct CalendarModel {
    struct Projection {
        std::size_t source_index;
        double start_day;
        bool phase_matched;
    };
    std::vector<Projection> projections;
    std::vector<std::size_t> excluded_indices;
};

// Learn date alignment from eligible samples only; no bundled table or clock access.
// Fractions are empty for the date API, otherwise one [0, 1) value per history row.
[[nodiscard]] CalendarModel project_calendar(std::span<const HistoricalWeek> history,
                                             Date target, EvidencePolicy policy,
                                             std::span<const double> start_fractions = {});

[[nodiscard]] int day_of_year(Date date);
[[nodiscard]] int year_length(Date date);

} // namespace lonedecrypt::core::detail
