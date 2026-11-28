#pragma once

#include <lonedecrypt/core/calendar_predictor.hpp>
#include <optional>

namespace lonedecrypt::core {

using UtcTime = std::chrono::sys_seconds;

struct CodeExpiry {
    // A publisher's observed expiry, not proof of an actual server transition.
    UtcTime expires_at;
    LaunchCodes codes;
    auto operator<=>(const CodeExpiry&) const = default;
};

struct ExpiryMatch {
    CodeExpiry observed;
    // Estimated seven-day cycle [start, end), rounded to the nearest second.
    // The start is modeled, not an imported observation of an exact start time.
    UtcTime estimated_start;
    UtcTime estimated_end;
    bool calendar_phase_matched = false;
};

struct ExpiryYearEvidence {
    int year = 0; // Year of the modeled source start (clock-aligned expiry minus 7 days).
    std::vector<ExpiryMatch> matches;
    bool conflicted = false;
};

struct ResetClockEvidence {
    int year = 0;
    std::chrono::seconds utc_time_of_day{};
    std::size_t supporting_codes = 0;
    std::size_t observed_codes = 0;
};

struct TimePrediction {
    UtcTime target;
    PredictionStatus status = PredictionStatus::NoEvidence;
    std::vector<Candidate> candidates;
    std::vector<ExpiryYearEvidence> evidence;
    std::vector<CodeExpiry> excluded_samples;
    std::size_t voting_years = 0;
    std::size_t conflicting_years = 0;
    // Latest eligible year's strict majority clock, if >= 3 distinct code
    // tuples were observed. A shared timing estimate, not independent votes.
    std::optional<ResetClockEvidence> reset_clock;

    [[nodiscard]] const LaunchCodes* codes() const noexcept;
};

class ExpiryPredictor {
public:
    // Owns validated, sorted, exactly deduplicated observations. UTC range:
    // [2019-01-01T00:00:00Z, 10000-01-01T00:00:00Z). Eight ASCII digits per silo.
    explicit ExpiryPredictor(std::span<const CodeExpiry> history);

    // Caller supplies an instant, with any local-to-UTC conversion already done.
    // No clock, timezone database, Qt, network or filesystem access at runtime.
    // Filter years before fitting: exclude target-year expiries/nominal starts;
    // PastYearsOnly also excludes future expiries. OtherYears permits future data.
    [[nodiscard]] TimePrediction predict(UtcTime target,
        EvidencePolicy policy = EvidencePolicy::PastYearsOnly) const;
    [[nodiscard]] std::span<const CodeExpiry> history() const noexcept;

private:
    std::vector<CodeExpiry> history_;
};

[[nodiscard]] std::span<const CodeExpiry> bundled_expiries();

} // namespace lonedecrypt::core
