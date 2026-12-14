#include "DspProcessor.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace
{
bool runAtRate(std::uint32_t sampleRate)
{
    constexpr std::size_t blockFrames = 257;
    constexpr std::size_t totalFrames = 32768;
    std::vector<float> audio(blockFrames * 2U);

    DspProcessor processor;
    processor.setSampleRate(sampleRate);
    processor.setEqBand(0, 6.0F);
    processor.setEqBand(5, -3.0F);
    processor.setBass(4.0F);
    processor.setClarity(3.0F);
    processor.setAmbience(2.5F);
    processor.setWidth(5.0F);
    processor.setMasterGain(2.0F);
    processor.setLeveling(2.0F);
    processor.setDynamicBoost(5.0F);

    bool changed = false;
    std::size_t processed = 0;
    while (processed < totalFrames) {
        const std::size_t frames = std::min(blockFrames, totalFrames - processed);
        audio.resize(frames * 2U);

        for (std::size_t frame = 0; frame < frames; ++frame) {
            const double time = static_cast<double>(processed + frame) /
                                static_cast<double>(sampleRate);
            const float left = static_cast<float>(
                1.45 * std::sin(2.0 * 3.141592653589793 * 110.0 * time) +
                0.22 * std::sin(2.0 * 3.141592653589793 * 2200.0 * time));
            const float right = static_cast<float>(
                1.35 * std::sin(2.0 * 3.141592653589793 * 110.0 * time + 0.13) +
                0.18 * std::sin(2.0 * 3.141592653589793 * 3300.0 * time));
            audio[frame * 2U] = left;
            audio[frame * 2U + 1U] = right;
        }

        processor.process(audio.data(), frames);

        for (const float sample : audio) {
            if (!std::isfinite(sample))
                return false;
            if (std::abs(sample) > 1.0F)
                return false;
            changed = changed || std::abs(sample) > 0.001F;
        }

        processed += frames;
    }

    return changed;
}

double measureToneRms(DspProcessor &processor, std::uint32_t sampleRate, double frequency)
{
    constexpr std::size_t blockFrames = 256;
    const std::size_t settleFrames = sampleRate / 4U;
    const std::size_t measureFrames = sampleRate / 3U;
    const std::size_t totalFrames = settleFrames + measureFrames;
    std::vector<float> audio(blockFrames * 2U);

    double squareSum = 0.0;
    std::size_t measuredSamples = 0;
    std::size_t processedFrames = 0;
    while (processedFrames < totalFrames) {
        const std::size_t frames = std::min(blockFrames, totalFrames - processedFrames);
        audio.resize(frames * 2U);

        for (std::size_t frame = 0; frame < frames; ++frame) {
            const double time = static_cast<double>(processedFrames + frame) /
                                static_cast<double>(sampleRate);
            const float sample = static_cast<float>(
                0.12 * std::sin(2.0 * 3.141592653589793 * frequency * time));
            audio[frame * 2U] = sample;
            audio[frame * 2U + 1U] = sample;
        }

        processor.process(audio.data(), frames);
        for (std::size_t frame = 0; frame < frames; ++frame) {
            if (processedFrames + frame < settleFrames)
                continue;
            squareSum += static_cast<double>(audio[frame * 2U]) * audio[frame * 2U];
            squareSum += static_cast<double>(audio[frame * 2U + 1U]) * audio[frame * 2U + 1U];
            measuredSamples += 2U;
        }
        processedFrames += frames;
    }

    return measuredSamples == 0 ? 0.0
        : std::sqrt(squareSum / static_cast<double>(measuredSamples));
}
}

int main()
{
    for (const std::uint32_t rate : {22050U, 44100U, 48000U, 88200U, 96000U, 176400U, 192000U}) {
        if (!runAtRate(rate))
            return 1;
    }

    DspProcessor liveChange;
    std::vector<float> block(512U * 2U, 0.75F);
    for (const std::uint32_t rate : {48000U, 96000U, 44100U, 192000U, 48000U}) {
        liveChange.setSampleRate(rate);
        liveChange.process(block.data(), block.size() / 2U);
        for (const float sample : block) {
            if (!std::isfinite(sample) || std::abs(sample) > 1.0F)
                return 2;
        }
    }

    // Ensure that the actual tone-shaping stages create a measurable,
    // intentional difference from a flat signal, not merely finite output.
    DspProcessor flatBass;
    DspProcessor enhancedBass;
    enhancedBass.setBass(8.0F);
    const double lowReference = measureToneRms(flatBass, 48000U, 70.0);
    const double lowEnhanced = measureToneRms(enhancedBass, 48000U, 70.0);
    if (lowReference <= 0.0 || lowEnhanced / lowReference < 1.7)
        return 3;

    DspProcessor flatClarity;
    DspProcessor enhancedClarity;
    enhancedClarity.setClarity(8.0F);
    const double highReference = measureToneRms(flatClarity, 48000U, 6000.0);
    const double highEnhanced = measureToneRms(enhancedClarity, 48000U, 6000.0);
    if (highReference <= 0.0 || highEnhanced / highReference < 1.3)
        return 4;

    return 0;
}
