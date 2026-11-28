#pragma once

#include <chrono>
#include <compare>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace lonedecrypt::core {

using Date = std::chrono::year_month_day;

// Text is intentional: leading zeroes are part of the eight-digit code.
struct LaunchCodes {
    std::string alpha;
    std::string bravo;
    std::string charlie;
    auto operator<=>(const LaunchCodes&) const = default;
};

struct HistoricalWeek {
    Date start;
    Date end; // Exclusive, calendar-date precision; not a server reset timestamp.
    LaunchCodes codes;
    auto operator<=>(const HistoricalWeek&) const = default;
};

enum class PredictionMode {
    ResetWeek, // Nearest estimated reset start, never more than half a week away.
    CalendarDay // Use the projected interval containing this calendar position.
};

enum class EvidencePolicy {
    PastYearsOnly, // Default: no same-year or future-year information.
    OtherYears // Explicit opt-in for leave-one-year-out analysis, never same-year.
};

struct PredictionOptions {
    PredictionMode mode = PredictionMode::CalendarDay;
    EvidencePolicy evidence = EvidencePolicy::PastYearsOnly;
    int tolerance_days = 3; // ResetWeek only; valid range 0..3 (a seven-day cycle).
};

enum class PredictionStatus { NoEvidence, Ambiguous, Predicted };

struct Candidate {
    LaunchCodes codes;
    std::size_t votes = 0;
};

struct CalendarMatch {
    HistoricalWeek observed;
    // Zero-based ordinal day in the target year. Fractional medians are calendar
    // estimates, not observations of a server reset time or a timezone conversion.
    double projected_start_day = 0;
    bool calendar_phase_matched = false;
};

struct YearEvidence {
    int year = 0;
    // All equally close starts / containing intervals. A conflicting year abstains.
    std::vector<CalendarMatch> matches;
    bool conflicted = false;
};

struct Prediction {
    Date target;
    PredictionMode mode;
    PredictionStatus status = PredictionStatus::NoEvidence;
    // Descending votes, then lexicographic codes for deterministic presentation.
    std::vector<Candidate> candidates;
    std::vector<YearEvidence> evidence;
    std::size_t voting_years = 0;
    std::size_t conflicting_years = 0;
    // Date outliers excluded using only eligible history; retained for inspection.
    std::vector<HistoricalWeek> excluded_samples;

    // A result requires a strict majority; plurality/ties remain visible as candidates.
    [[nodiscard]] const LaunchCodes* codes() const noexcept;
};

class CalendarPredictor {
public:
    // Copies, validates, sorts and deduplicates input; immutable after construction.
    // Invalid dates, non-seven-day intervals or non-eight-digit codes throw
    // std::invalid_argument. Supported calendar years: 2019..9999.
    explicit CalendarPredictor(std::span<const HistoricalWeek> history);

    // Pure offline operation; does not consult clocks, timezone databases, files or Qt.
    // Invalid target/options throw std::invalid_argument.
    [[nodiscard]] Prediction predict(Date target, PredictionOptions options = {}) const;
    [[nodiscard]] std::span<const HistoricalWeek> history() const noexcept;

private:
    std::vector<HistoricalWeek> history_;
};

// Compiled-in, versioned 52-triplet archive. No runtime resource path or download.
[[nodiscard]] std::span<const HistoricalWeek> bundled_history();
[[nodiscard]] std::span<const LaunchCodes> bundled_code_table();

} // namespace lonedecrypt::core
