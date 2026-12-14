#include "DspProcessor.h"

#include <cmath>
#include <cstddef>
#include <vector>

int main()
{
    constexpr std::size_t frames = 4096;
    std::vector<float> audio(frames * 2U);

    for (std::size_t i = 0; i < frames; ++i) {
        const float sample = 1.7F * std::sin(static_cast<float>(i) * 0.071F);
        audio[i * 2U] = sample;
        audio[i * 2U + 1U] = sample;
    }

    DspProcessor processor;
    processor.setEqBand(5, 5.0F);
    processor.setBass(4.0F);
    processor.setClarity(3.0F);
    processor.setAmbience(2.0F);
    processor.setWidth(4.0F);
    processor.setMasterGain(0.0F);
    processor.setLeveling(2.0F);
    processor.setDynamicBoost(5.0F);
    processor.process(audio.data(), frames);

    bool changed = false;
    for (const float sample : audio) {
        if (!std::isfinite(sample))
            return 1;
        if (std::abs(sample) > 0.001F)
            changed = true;
        if (std::abs(sample) > 1.0F)
            return 2;
    }
    return changed ? 0 : 3;
}
