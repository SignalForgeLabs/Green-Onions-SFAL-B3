#pragma once

#include <cmath>

namespace GreenOnions::DSP
{

class PercussionEngine
{
public:
    struct Settings
    {
        bool enabled       = false;
        bool soft          = false; // false = Normal, true = Soft
        bool fast          = true;  // true = Fast (~150ms), false = Slow (~500ms)
        bool thirdHarmonic = false; // false = 2nd (4'), true = 3rd (2-2/3')
    };

    void prepare(double sampleRate) noexcept
    {
        sr_ = (sampleRate > 1000.0) ? sampleRate : 44100.0;
        // Exponential decay coefficients (time to -40 dB / ~1% amplitude)
        // Fast ~150 ms, Slow ~500 ms
        fastCoeff_   = std::exp(-4.60517f / static_cast<float>(0.150 * sr_));
        slowCoeff_   = std::exp(-4.60517f / static_cast<float>(0.500 * sr_));
        // ~5 ms anti-click smoothing for ON/OFF and NORM/SOFT switches
        smoothCoeff_ = 1.0f - std::exp(-1.0f / static_cast<float>(0.005 * sr_));
        reset();
    }

    void reset() noexcept
    {
        envelope_    = 0.0f;
        enableGain_  = 0.0f;
        levelSmooth_ = 0.95f;
        initialized_ = false;
    }

    // Call ONLY when Upper Manual transitions from 0 held keys -> >= 1 held keys
    void triggerSingle() noexcept
    {
        envelope_ = 1.0f;
    }

    // Advance envelope by 1 sample and return current percussion gain multiplier
    float processSample(const Settings& s) noexcept
    {
        const float targetEnable = s.enabled ? 1.0f : 0.0f;
        const float targetLevel  = s.soft ? 0.48f : 0.95f;
        if (!initialized_)
        {
            enableGain_  = targetEnable;
            levelSmooth_ = targetLevel;
            initialized_ = true;
        }
        else
        {
            enableGain_  += (targetEnable - enableGain_)  * smoothCoeff_;
            levelSmooth_ += (targetLevel  - levelSmooth_) * smoothCoeff_;
        }

        const float current = envelope_;
        const float coeff   = (s.fast || !s.enabled) ? fastCoeff_ : slowCoeff_;
        envelope_ *= coeff;
        if (envelope_ < 1e-6f) envelope_ = 0.0f;

        if (enableGain_ <= 1e-5f)
            return 0.0f;

        return current * levelSmooth_ * enableGain_;
    }

    // Authentic B-3 detail: engaging Percussion drops the Upper Manual 1' drawbar (busbar #9)
    static bool stealsFirstFootDrawbar(const Settings& s) noexcept
    {
        return s.enabled;
    }

    // Authentic B-3 detail: Normal Percussion dips Upper Manual drawbars by ~3 dB
    static float upperDrawbarAttenuation(const Settings& s) noexcept
    {
        return (s.enabled && !s.soft) ? 0.7071f : 1.0f;
    }

    float getCurrentEnvelope() const noexcept { return envelope_; }

private:
    double sr_          = 44100.0;
    float  fastCoeff_   = 0.999f;
    float  slowCoeff_   = 0.9997f;
    float  smoothCoeff_ = 0.004f;
    float  envelope_    = 0.0f;
    float  enableGain_  = 0.0f;
    float  levelSmooth_ = 0.95f;
    bool   initialized_ = false;
};

} // namespace GreenOnions::DSP
