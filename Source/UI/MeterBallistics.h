#pragma once

#include <algorithm>

namespace hordak::ui
{

// Turns the peak level of each block into the reading a meter shows: the reading jumps up at once, and falls at a
// fixed rate, so a short peak stays long enough to be seen.
class MeterBallistics
{
public:
    static constexpr float silenceDb = -100.0f;

    explicit MeterBallistics (float fallDbPerSecond = 30.0f) noexcept
        : fallRate (fallDbPerSecond)
    {
    }

    // peakDb: the highest level since the last update. elapsedSeconds: the time since the last update.
    void update (float peakDb, float elapsedSeconds) noexcept
    {
        if (peakDb > displayDb)
            displayDb = peakDb;
        else
            displayDb = std::max (peakDb, std::max (silenceDb, displayDb - fallRate * elapsedSeconds));
    }

    float getDb() const noexcept { return displayDb; }

private:
    float fallRate;
    float displayDb = silenceDb;
};

} // namespace hordak::ui
