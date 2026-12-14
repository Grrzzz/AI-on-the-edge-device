#ifndef VALUEGUARD_H
#define VALUEGUARD_H

#include <algorithm>

/**
 * Self-healing plausibility guard for one number sequence (runtime state only, nothing is stored).
 *
 * The max. rate check alone has a gap: a misread value that is larger than the real value but still below the
 * max. rate is accepted and becomes the new reference (fallback value). From then on every correct reading is
 * "negative" and is discarded until the meter catches up - which can take many hours.
 *
 * Two mechanisms close the gap:
 *  1. Hold: an increase that is clearly larger than the recent steps is not taken over at once. It has to be
 *     confirmed by the following readings (they must not fall back). Until then the last good value stays.
 *  2. Rollback: if such a jump was taken over anyway and the following readings are consistently slightly
 *     below it (but at or above the value before the jump), the jump was the outlier and the reference
 *     is set to the new, consistent readings.
 *
 * The class has no dependencies so that it can be replayed against recorded data logs.
 */
class ValueGuard {
  public:
    enum Result {
        ACCEPT,                   // normal reading, take over
        ACCEPT_AFTER_CONFIRM,     // large step, confirmed by following readings, take over
        ACCEPT_OUTLIER_DISCARDED, // normal reading, a pending large step was an outlier and is dropped
        HOLD_NEW,                 // large step, first sighting, keep last good value
        HOLD_PENDING              // large step, still waiting for confirmation, keep last good value
    };

    static constexpr int CONFIRM_READINGS = 3;    // Readings that have to agree on a large step (including the first one)
    static constexpr int ROLLBACK_READINGS = 5;   // Consistent readings below a taken-over jump to roll it back
    static constexpr int JUMP_WATCH_READINGS = 10; // Normal readings after which a taken-over jump counts as correct
    static constexpr double STEP_DECAY = 0.999;   // Decay of the largest recent step per reading (about 700 readings half-life)
    static constexpr double STEP_FACTOR = 3.0;    // A step larger than this times the recent largest step is a jump
    static constexpr double FLOOR_SHARE = 0.05;   // Lower limit of the jump size, share of the allowed delta (max. rate)
    static constexpr double TOLERANCE_SHARE = 0.25; // Tolerance for "readings agree", share of the jump size

    void reset() { *this = ValueGuard(); }

    /** Size of an increase between two readings from which it is treated as jump. */
    double jumpLimit(double allowedDelta) const { return std::max(STEP_FACTOR * stepMax, FLOOR_SHARE * allowedDelta); }

    /**
     * Reading that passed the max. rate and negative rate checks.
     * @param allowedDelta max. increase since the fallback value according to the rate check; 0 = rate check off (guard inactive)
     */
    Result checkAccepted(double value, double fallback, double allowedDelta)
    {
        if (allowedDelta <= 0) {
            candidateActive = false;
            return ACCEPT;
        }

        const double limit = jumpLimit(allowedDelta);
        const double tolerance = TOLERANCE_SHARE * limit;
        const double delta = value - fallback;

        if (delta > limit) { // Large step
            if (candidateActive && value >= candidateValue - tolerance) {
                candidateCount++;
                candidateValue = value;
                if (candidateCount >= CONFIRM_READINGS) { // Confirmed
                    candidateActive = false;
                    jumpActive = true;
                    jumpPre = fallback;
                    jumpValue = value;
                    jumpNormalCount = 0;
                    negativeCount = 0;
                    return ACCEPT_AFTER_CONFIRM;
                }
                return HOLD_PENDING;
            }

            candidateActive = true; // First sighting, or the earlier candidate fell back and this is a new one
            candidateValue = value;
            candidateCount = 1;
            return HOLD_NEW;
        }

        const bool discarded = candidateActive;
        candidateActive = false;
        negativeCount = 0;
        stepMax = std::max(stepMax * STEP_DECAY, std::max(delta, 0.0));
        if (jumpActive && value >= jumpValue) {
            if (++jumpNormalCount >= JUMP_WATCH_READINGS) {
                jumpActive = false;
            }
        }
        return discarded ? ACCEPT_OUTLIER_DISCARDED : ACCEPT;
    }

    /**
     * Reading that was discarded because of a negative rate.
     * @return true: the last taken-over jump was an outlier, take this reading over as the new reference
     */
    bool checkNegative(double value, double allowedDelta)
    {
        if (!jumpActive || allowedDelta <= 0) {
            negativeCount = 0;
            return false;
        }

        const double limit = jumpLimit(allowedDelta);
        const double tolerance = TOLERANCE_SHARE * limit;

        // Must be a plausible value from before the jump up to just below the jump
        if (value < jumpPre - tolerance || value >= jumpValue - limit) {
            negativeCount = 0;
            return false;
        }

        if (negativeCount > 0 && value < negativeLast - tolerance) { // Readings do not agree (must not fall)
            negativeCount = 0;
        }
        negativeCount++;
        negativeLast = value;

        if (negativeCount >= ROLLBACK_READINGS) {
            jumpActive = false;
            negativeCount = 0;
            candidateActive = false;
            return true;
        }
        return false;
    }

    double getJumpValue() const { return jumpValue; }

  private:
    double stepMax = 0.0; // Largest recent step between two taken-over readings (decays)

    bool candidateActive = false; // Large step waiting for confirmation
    double candidateValue = 0.0;
    int candidateCount = 0;

    bool jumpActive = false; // A large step was taken over recently and is still under watch
    double jumpPre = 0.0;    // Reference value before the jump
    double jumpValue = 0.0;  // Reference value taken over with the jump
    int jumpNormalCount = 0;

    int negativeCount = 0; // Consecutive consistent readings below the jump
    double negativeLast = 0.0;
};

#endif // VALUEGUARD_H
