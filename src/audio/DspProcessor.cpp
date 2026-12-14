#include "DspProcessor.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr std::array<double, DspProcessor::EqBandCount> Frequencies{
    62.5, 116.0, 214.0, 397.0, 735.0, 1360.0, 2520.0, 4670.0, 8640.0, 16000.0
};
constexpr double Pi = 3.14159265358979323846;
constexpr float LimiterCeiling = 0.955F;
}

void DspProcessor::Biquad::configurePeaking(double sampleRate, double frequency,
                                             double q, double gainDb) noexcept
{
    if (std::abs(gainDb) < 0.001) {
        b0 = 1.0; b1 = 0.0; b2 = 0.0; a1 = 0.0; a2 = 0.0;
        return;
    }

    const double a = std::pow(10.0, gainDb / 40.0);
    const double w0 = 2.0 * Pi * frequency / sampleRate;
    const double cosine = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * q);
    const double a0 = 1.0 + alpha / a;

    b0 = (1.0 + alpha * a) / a0;
    b1 = (-2.0 * cosine) / a0;
    b2 = (1.0 - alpha * a) / a0;
    a1 = (-2.0 * cosine) / a0;
    a2 = (1.0 - alpha / a) / a0;
}

float DspProcessor::Biquad::processLeft(float input) noexcept
{
    const double output = b0 * input + z1Left;
    z1Left = b1 * input - a1 * output + z2Left;
    z2Left = b2 * input - a2 * output;
    return static_cast<float>(output);
}

float DspProcessor::Biquad::processRight(float input) noexcept
{
    const double output = b0 * input + z1Right;
    z1Right = b1 * input - a1 * output + z2Right;
    z2Right = b2 * input - a2 * output;
    return static_cast<float>(output);
}

DspProcessor::DspProcessor()
{
    m_lastEqGain.fill(999.0F);
    for (auto &gain : m_eqGain)
        gain.store(0.0F, std::memory_order_relaxed);
    m_bassFilter.configurePeaking(SampleRate, 90.0, 2.5, 0.0);
}

void DspProcessor::setEqBand(std::size_t index, float gainDb) noexcept
{
    if (index < EqBandCount)
        m_eqGain[index].store(std::clamp(gainDb, -12.0F, 12.0F), std::memory_order_relaxed);
}

void DspProcessor::setBass(float amount) noexcept
{
    m_bass.store(std::clamp(amount, 0.0F, 10.0F), std::memory_order_relaxed);
}

void DspProcessor::setClarity(float amount) noexcept
{
    m_clarity.store(std::clamp(amount, 0.0F, 10.0F), std::memory_order_relaxed);
}

void DspProcessor::setAmbience(float amount) noexcept
{
    m_ambience.store(std::clamp(amount, 0.0F, 10.0F), std::memory_order_relaxed);
}

void DspProcessor::setWidth(float amount) noexcept
{
    m_width.store(std::clamp(amount, 0.0F, 10.0F), std::memory_order_relaxed);
}

void DspProcessor::setMasterGain(float gainDb) noexcept
{
    m_masterGainDb.store(std::clamp(gainDb, -18.0F, 6.0F), std::memory_order_relaxed);
}

void DspProcessor::setLeveling(float amount) noexcept
{
    m_leveling.store(std::clamp(amount, 0.0F, 10.0F), std::memory_order_relaxed);
}

void DspProcessor::setDynamicBoost(float amount) noexcept
{
    m_dynamicBoost.store(std::clamp(amount, 0.0F, 10.0F), std::memory_order_relaxed);
}

void DspProcessor::process(float *samples, std::size_t frames) noexcept
{
    if (samples == nullptr || frames == 0)
        return;

    double squareSum = 0.0;
    for (std::size_t i = 0; i < frames * 2U; ++i)
        squareSum += static_cast<double>(samples[i]) * samples[i];
    const float inputRms = static_cast<float>(std::sqrt(squareSum / static_cast<double>(frames * 2U)));

    const float leveling = m_leveling.load(std::memory_order_relaxed) / 10.0F;
    if (leveling > 0.001F && inputRms > 0.00001F) {
        const float maximumGain = 1.0F + leveling * 1.2F;
        const float desiredGain = std::clamp(0.115F / inputRms, 0.65F, maximumGain);
        const float smoothing = desiredGain < m_levelingGain ? 0.32F : 0.025F;
        m_levelingGain += (desiredGain - m_levelingGain) * smoothing;
    } else {
        m_levelingGain += (1.0F - m_levelingGain) * 0.04F;
    }

    for (std::size_t band = 0; band < EqBandCount; ++band) {
        const float gain = m_eqGain[band].load(std::memory_order_relaxed);
        if (std::abs(gain - m_lastEqGain[band]) > 0.01F) {
            m_eq[band].configurePeaking(SampleRate, Frequencies[band], 1.6, gain);
            m_lastEqGain[band] = gain;
        }
    }

    const float bassAmount = m_bass.load(std::memory_order_relaxed);
    m_bassFilter.configurePeaking(SampleRate, 90.0, 2.5, static_cast<double>(bassAmount) * 0.8);

    const float clarity = m_clarity.load(std::memory_order_relaxed) / 10.0F;
    const float ambience = m_ambience.load(std::memory_order_relaxed) / 10.0F;
    const float width = 1.0F + (m_width.load(std::memory_order_relaxed) / 10.0F) * 0.55F;
    const float master = std::pow(10.0F, m_masterGainDb.load(std::memory_order_relaxed) / 20.0F);
    const float dynamicBoost = std::pow(10.0F,
        (m_dynamicBoost.load(std::memory_order_relaxed) * 0.4F) / 20.0F);
    const float outputGain = master * dynamicBoost * m_levelingGain;
    const float wet = ambience * 0.16F;
    constexpr float trebleSmoothing = 0.16F;
    constexpr float limiterRelease = 0.0025F;

    for (std::size_t frame = 0; frame < frames; ++frame) {
        float left = samples[frame * 2];
        float right = samples[frame * 2 + 1];

        for (auto &filter : m_eq) {
            left = filter.processLeft(left);
            right = filter.processRight(right);
        }

        left = m_bassFilter.processLeft(left);
        right = m_bassFilter.processRight(right);

        if (clarity > 0.001F) {
            m_trebleLowLeft += trebleSmoothing * (left - m_trebleLowLeft);
            m_trebleLowRight += trebleSmoothing * (right - m_trebleLowRight);
            const float highLeft = left - m_trebleLowLeft;
            const float highRight = right - m_trebleLowRight;
            const float drive = 1.0F + clarity * 2.4F;
            left += (std::tanh(highLeft * drive) - highLeft) * clarity * 0.18F;
            right += (std::tanh(highRight * drive) - highRight) * clarity * 0.18F;
        }

        const std::size_t readLeft = (m_delayPosition + DelaySize - 5600) % DelaySize;
        const std::size_t readRight = (m_delayPosition + DelaySize - 6900) % DelaySize;
        const float delayedLeft = m_delayLeft[readLeft];
        const float delayedRight = m_delayRight[readRight];
        m_delayLeft[m_delayPosition] = left + delayedRight * 0.22F;
        m_delayRight[m_delayPosition] = right + delayedLeft * 0.22F;
        m_delayPosition = (m_delayPosition + 1) % DelaySize;
        left = left * (1.0F - wet * 0.35F) + delayedLeft * wet;
        right = right * (1.0F - wet * 0.35F) + delayedRight * wet;

        const float mid = (left + right) * 0.5F;
        const float side = (left - right) * 0.5F * width;
        left = mid + side;
        right = mid - side;

        left *= outputGain;
        right *= outputGain;

        const float peak = std::max(std::abs(left), std::abs(right));
        const float wantedGain = peak > LimiterCeiling ? LimiterCeiling / peak : 1.0F;
        if (wantedGain < m_limiterGain)
            m_limiterGain = wantedGain;
        else
            m_limiterGain += (1.0F - m_limiterGain) * limiterRelease;

        samples[frame * 2] = std::clamp(left * m_limiterGain, -0.999F, 0.999F);
        samples[frame * 2 + 1] = std::clamp(right * m_limiterGain, -0.999F, 0.999F);
    }
}
