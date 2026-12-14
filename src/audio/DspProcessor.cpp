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
constexpr std::array<double, 4> ReverbDelayLeft{1493.0, 1601.0, 1867.0, 1999.0};
constexpr std::array<double, 4> ReverbDelayRight{1559.0, 1663.0, 1913.0, 2053.0};

float smoothingCoefficient(double sampleRate, double milliseconds) noexcept
{
    const double time = std::max(1.0, sampleRate * milliseconds / 1000.0);
    return static_cast<float>(1.0 - std::exp(-1.0 / time));
}
}

void DspProcessor::Biquad::configurePeaking(double sampleRate, double frequency,
                                             double q, double gainDb) noexcept
{
    if (sampleRate <= 0.0 || frequency <= 0.0 || q <= 0.0 || std::abs(gainDb) < 0.001) {
        targetB0 = 1.0; targetB1 = 0.0; targetB2 = 0.0;
        targetA1 = 0.0; targetA2 = 0.0;
        return;
    }

    const double safeFrequency = std::clamp(frequency, 10.0, sampleRate * 0.45);
    const double a = std::pow(10.0, gainDb / 40.0);
    const double w0 = 2.0 * Pi * safeFrequency / sampleRate;
    const double cosine = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * q);
    const double a0 = 1.0 + alpha / a;

    targetB0 = (1.0 + alpha * a) / a0;
    targetB1 = (-2.0 * cosine) / a0;
    targetB2 = (1.0 - alpha * a) / a0;
    targetA1 = (-2.0 * cosine) / a0;
    targetA2 = (1.0 - alpha / a) / a0;
}

void DspProcessor::Biquad::configureLowShelf(double sampleRate, double frequency,
                                              double gainDb) noexcept
{
    if (sampleRate <= 0.0 || frequency <= 0.0 || std::abs(gainDb) < 0.001) {
        targetB0 = 1.0; targetB1 = 0.0; targetB2 = 0.0;
        targetA1 = 0.0; targetA2 = 0.0;
        return;
    }

    const double safeFrequency = std::clamp(frequency, 10.0, sampleRate * 0.45);
    const double a = std::pow(10.0, gainDb / 40.0);
    const double w0 = 2.0 * Pi * safeFrequency / sampleRate;
    const double cosine = std::cos(w0);
    const double sine = std::sin(w0);
    const double alpha = sine / std::sqrt(2.0);
    const double beta = 2.0 * std::sqrt(a) * alpha;
    const double a0 = (a + 1.0) + (a - 1.0) * cosine + beta;

    targetB0 = a * ((a + 1.0) - (a - 1.0) * cosine + beta) / a0;
    targetB1 = 2.0 * a * ((a - 1.0) - (a + 1.0) * cosine) / a0;
    targetB2 = a * ((a + 1.0) - (a - 1.0) * cosine - beta) / a0;
    targetA1 = -2.0 * ((a - 1.0) + (a + 1.0) * cosine) / a0;
    targetA2 = ((a + 1.0) + (a - 1.0) * cosine - beta) / a0;
}

void DspProcessor::Biquad::configureHighShelf(double sampleRate, double frequency,
                                               double gainDb) noexcept
{
    if (sampleRate <= 0.0 || frequency <= 0.0 || std::abs(gainDb) < 0.001) {
        targetB0 = 1.0; targetB1 = 0.0; targetB2 = 0.0;
        targetA1 = 0.0; targetA2 = 0.0;
        return;
    }

    const double safeFrequency = std::clamp(frequency, 10.0, sampleRate * 0.45);
    const double a = std::pow(10.0, gainDb / 40.0);
    const double w0 = 2.0 * Pi * safeFrequency / sampleRate;
    const double cosine = std::cos(w0);
    const double sine = std::sin(w0);
    const double alpha = sine / std::sqrt(2.0);
    const double beta = 2.0 * std::sqrt(a) * alpha;
    const double a0 = (a + 1.0) - (a - 1.0) * cosine + beta;

    targetB0 = a * ((a + 1.0) + (a - 1.0) * cosine + beta) / a0;
    targetB1 = -2.0 * a * ((a - 1.0) + (a + 1.0) * cosine) / a0;
    targetB2 = a * ((a + 1.0) + (a - 1.0) * cosine - beta) / a0;
    targetA1 = 2.0 * ((a - 1.0) - (a + 1.0) * cosine) / a0;
    targetA2 = ((a + 1.0) - (a - 1.0) * cosine - beta) / a0;
}

void DspProcessor::Biquad::smooth(double coefficient) noexcept
{
    b0 += (targetB0 - b0) * coefficient;
    b1 += (targetB1 - b1) * coefficient;
    b2 += (targetB2 - b2) * coefficient;
    a1 += (targetA1 - a1) * coefficient;
    a2 += (targetA2 - a2) * coefficient;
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
    configureForSampleRate(48000);
}

void DspProcessor::setSampleRate(std::uint32_t sampleRate) noexcept
{
    if (sampleRate >= 22050 && sampleRate <= 192000)
        m_sampleRate.store(sampleRate, std::memory_order_relaxed);
}

std::uint32_t DspProcessor::sampleRate() const noexcept
{
    return m_sampleRate.load(std::memory_order_relaxed);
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

void DspProcessor::configureForSampleRate(std::uint32_t sampleRate) noexcept
{
    if (sampleRate == m_configuredSampleRate)
        return;

    const bool changingRate = m_configuredSampleRate != 0;
    if (changingRate) {
        // Old delay/filter state belongs to a different sample clock. Reset it
        // once at the format transition so the new rate cannot replay stale
        // samples or index an old look-ahead window.
        for (auto &line : m_reverbLeft)
            line.fill(0.0F);
        for (auto &line : m_reverbRight)
            line.fill(0.0F);
        m_reverbDampLeft.fill(0.0F);
        m_reverbDampRight.fill(0.0F);
        m_reverbPositionLeft.fill(0);
        m_reverbPositionRight.fill(0);
        m_limiterDelayLeft.fill(0.0F);
        m_limiterDelayRight.fill(0.0F);
        m_limiterPosition = 0;
        m_limiterCount = 0;
        m_limiterGain = 1.0F;
        m_trebleLowLeft = 0.0F;
        m_trebleLowRight = 0.0F;
        m_bassLowLeft = 0.0F;
        m_bassLowRight = 0.0F;
        for (auto &filter : m_eq)
            filter = Biquad{};
        m_bassFilter = Biquad{};
        m_clarityFilter = Biquad{};
    }

    const double rate = static_cast<double>(sampleRate);
    for (std::size_t band = 0; band < EqBandCount; ++band) {
        const float gain = m_eqGain[band].load(std::memory_order_relaxed);
        m_eq[band].configurePeaking(rate, Frequencies[band], 1.6, gain);
        m_lastEqGain[band] = gain;
    }

    m_bassFilter.configureLowShelf(rate, 105.0,
        static_cast<double>(m_bass.load(std::memory_order_relaxed)) * 0.9);
    m_clarityFilter.configureHighShelf(rate, 3600.0,
        static_cast<double>(m_clarity.load(std::memory_order_relaxed)) * 0.55);

    for (std::size_t i = 0; i < 4; ++i) {
        const auto leftLength = static_cast<std::size_t>(
            std::llround(ReverbDelayLeft[i] * rate / 48000.0));
        const auto rightLength = static_cast<std::size_t>(
            std::llround(ReverbDelayRight[i] * rate / 48000.0));
        m_reverbLengthLeft[i] = std::clamp<std::size_t>(leftLength, 1, ReverbBufferSize - 1);
        m_reverbLengthRight[i] = std::clamp<std::size_t>(rightLength, 1, ReverbBufferSize - 1);
        m_reverbPositionLeft[i] %= m_reverbLengthLeft[i];
        m_reverbPositionRight[i] %= m_reverbLengthRight[i];
    }

    m_limiterDelayLength = std::clamp<std::size_t>(
        static_cast<std::size_t>(std::llround(rate * 0.00075)),
        1, MaxLimiterDelay - 1);
    if (!changingRate)
        m_limiterPosition %= m_limiterDelayLength;
    m_configuredSampleRate = sampleRate;
}

void DspProcessor::process(float *samples, std::size_t frames) noexcept
{
    if (samples == nullptr || frames == 0)
        return;

    const std::uint32_t currentRate = m_sampleRate.load(std::memory_order_relaxed);
    configureForSampleRate(currentRate);
    const double rate = static_cast<double>(currentRate);

    double squareSum = 0.0;
    for (std::size_t i = 0; i < frames * 2U; ++i)
        squareSum += static_cast<double>(samples[i]) * samples[i];
    const float inputRms = static_cast<float>(
        std::sqrt(squareSum / static_cast<double>(frames * 2U)));

    const float levelingAmount = m_leveling.load(std::memory_order_relaxed) / 10.0F;
    float levelingTarget = 1.0F;
    if (levelingAmount > 0.001F && inputRms > 0.00001F) {
        const float maxGain = 1.0F + levelingAmount * 3.0F;
        levelingTarget = std::clamp(0.125F / inputRms, 0.65F, maxGain);
    }
    const double levelingTime = levelingTarget < m_levelingGain ? 25.0 : 300.0;
    const float levelingAlpha = static_cast<float>(
        1.0 - std::exp(-static_cast<double>(frames) / (rate * levelingTime / 1000.0)));
    m_levelingGain += (levelingTarget - m_levelingGain) * levelingAlpha;

    for (std::size_t band = 0; band < EqBandCount; ++band) {
        const float gain = m_eqGain[band].load(std::memory_order_relaxed);
        if (std::abs(gain - m_lastEqGain[band]) > 0.01F) {
            m_eq[band].configurePeaking(rate, Frequencies[band], 1.6, gain);
            m_lastEqGain[band] = gain;
        }
    }

    const float bassAmount = m_bass.load(std::memory_order_relaxed);
    const float bassNormalized = bassAmount / 10.0F;
    m_bassFilter.configureLowShelf(rate, 105.0,
        static_cast<double>(bassAmount) * 0.9);
    const float clarityAmount = m_clarity.load(std::memory_order_relaxed);
    m_clarityFilter.configureHighShelf(rate, 3600.0,
        static_cast<double>(clarityAmount) * 0.55);
    const float clarityTarget = clarityAmount / 10.0F;
    const float ambienceTarget = m_ambience.load(std::memory_order_relaxed) / 10.0F;
    const float widthTarget = 1.0F + (m_width.load(std::memory_order_relaxed) / 10.0F) * 0.8F;
    const float dynamicGain = std::pow(10.0F,
        (m_dynamicBoost.load(std::memory_order_relaxed) * 0.6F) / 20.0F);
    const float masterGain = std::pow(10.0F,
        m_masterGainDb.load(std::memory_order_relaxed) / 20.0F);
    const float outputGainTarget = masterGain * dynamicGain * m_levelingGain;

    const float coefficientAlpha = smoothingCoefficient(rate, 18.0);
    const float claritySmoothing = smoothingCoefficient(rate, 8.0);
    const float ambienceSmoothing = smoothingCoefficient(rate, 30.0);
    const float widthSmoothing = smoothingCoefficient(rate, 20.0);
    const float outputSmoothing = smoothingCoefficient(rate, 20.0);
    const float trebleSmoothing = smoothingCoefficient(rate, 0.7);
    const float bassHarmonicsAlpha = static_cast<float>(
        1.0 - std::exp(-2.0 * Pi * 135.0 / rate));
    constexpr float reverbFeedback = 0.72F;
    constexpr float reverbDamping = 0.22F;
    constexpr float limiterReleaseMs = 90.0F;

    for (std::size_t frame = 0; frame < frames; ++frame) {
        float left = samples[frame * 2U];
        float right = samples[frame * 2U + 1U];

        for (auto &filter : m_eq) {
            filter.smooth(coefficientAlpha);
            left = filter.processLeft(left);
            right = filter.processRight(right);
        }

        m_bassFilter.smooth(coefficientAlpha);
        left = m_bassFilter.processLeft(left);
        right = m_bassFilter.processRight(right);

        // Add a restrained second/third-harmonic layer to bass fundamentals.
        // This helps bass remain perceptible on playback chains with weak low-end response.
        if (bassNormalized > 0.001F) {
            m_bassLowLeft += bassHarmonicsAlpha * (left - m_bassLowLeft);
            m_bassLowRight += bassHarmonicsAlpha * (right - m_bassLowRight);
            const float bassDrive = 1.0F + bassNormalized * 2.2F;
            const float bassHarmonicMix = bassNormalized * 0.10F;
            left += (std::tanh(m_bassLowLeft * bassDrive) - m_bassLowLeft) * bassHarmonicMix;
            right += (std::tanh(m_bassLowRight * bassDrive) - m_bassLowRight) * bassHarmonicMix;
        } else {
            m_bassLowLeft += bassHarmonicsAlpha * (left - m_bassLowLeft);
            m_bassLowRight += bassHarmonicsAlpha * (right - m_bassLowRight);
        }

        m_clarityFilter.smooth(coefficientAlpha);
        left = m_clarityFilter.processLeft(left);
        right = m_clarityFilter.processRight(right);

        m_claritySmoothed += (clarityTarget - m_claritySmoothed) * claritySmoothing;
        if (m_claritySmoothed > 0.001F) {
            m_trebleLowLeft += trebleSmoothing * (left - m_trebleLowLeft);
            m_trebleLowRight += trebleSmoothing * (right - m_trebleLowRight);
            const float highLeft = left - m_trebleLowLeft;
            const float highRight = right - m_trebleLowRight;
            const float drive = 1.0F + m_claritySmoothed * 2.4F;
            left += (std::tanh(highLeft * drive) - highLeft) * m_claritySmoothed * 0.22F;
            right += (std::tanh(highRight * drive) - highRight) * m_claritySmoothed * 0.22F;
        }

        // Four-line stereo feedback-delay network: decorrelated delays and a
        // Hadamard feedback matrix produce a dense, diffuse plate-style tail.
        m_ambienceSmoothed += (ambienceTarget - m_ambienceSmoothed) * ambienceSmoothing;
        float wetLeft = 0.0F;
        float wetRight = 0.0F;
        if (m_ambienceSmoothed > 0.0005F) {
            std::array<float, 4> tapsLeft{};
            std::array<float, 4> tapsRight{};
            for (std::size_t line = 0; line < 4; ++line) {
                const std::size_t readLeft = m_reverbPositionLeft[line];
                const std::size_t readRight = m_reverbPositionRight[line];
                tapsLeft[line] = m_reverbDampLeft[line] =
                    m_reverbDampLeft[line] +
                    reverbDamping * (m_reverbLeft[line][readLeft] - m_reverbDampLeft[line]);
                tapsRight[line] = m_reverbDampRight[line] =
                    m_reverbDampRight[line] +
                    reverbDamping * (m_reverbRight[line][readRight] - m_reverbDampRight[line]);
            }

            const float sumLeft = tapsLeft[0] + tapsLeft[1] + tapsLeft[2] + tapsLeft[3];
            const float sumRight = tapsRight[0] + tapsRight[1] + tapsRight[2] + tapsRight[3];
            const std::array<float, 4> matrixLeft{
                (sumLeft) * 0.5F, (tapsLeft[0] - tapsLeft[1] + tapsLeft[2] - tapsLeft[3]) * 0.5F,
                (tapsLeft[0] + tapsLeft[1] - tapsLeft[2] - tapsLeft[3]) * 0.5F,
                (tapsLeft[0] - tapsLeft[1] - tapsLeft[2] + tapsLeft[3]) * 0.5F
            };
            const std::array<float, 4> matrixRight{
                (sumRight) * 0.5F, (tapsRight[0] - tapsRight[1] + tapsRight[2] - tapsRight[3]) * 0.5F,
                (tapsRight[0] + tapsRight[1] - tapsRight[2] - tapsRight[3]) * 0.5F,
                (tapsRight[0] - tapsRight[1] - tapsRight[2] + tapsRight[3]) * 0.5F
            };

            const float crossLeft = left + 0.12F * right;
            const float crossRight = right + 0.12F * left;
            for (std::size_t line = 0; line < 4; ++line) {
                m_reverbLeft[line][m_reverbPositionLeft[line]] =
                    crossLeft * 0.25F + reverbFeedback * matrixLeft[line];
                m_reverbRight[line][m_reverbPositionRight[line]] =
                    crossRight * 0.25F + reverbFeedback * matrixRight[line];
                m_reverbPositionLeft[line] =
                    (m_reverbPositionLeft[line] + 1U) % m_reverbLengthLeft[line];
                m_reverbPositionRight[line] =
                    (m_reverbPositionRight[line] + 1U) % m_reverbLengthRight[line];
            }

            wetLeft = sumLeft * 0.25F;
            wetRight = sumRight * 0.25F;
        } else {
            for (std::size_t line = 0; line < 4; ++line) {
                m_reverbLeft[line][m_reverbPositionLeft[line]] = 0.0F;
                m_reverbRight[line][m_reverbPositionRight[line]] = 0.0F;
                m_reverbPositionLeft[line] =
                    (m_reverbPositionLeft[line] + 1U) % m_reverbLengthLeft[line];
                m_reverbPositionRight[line] =
                    (m_reverbPositionRight[line] + 1U) % m_reverbLengthRight[line];
            }
        }

        const float wet = m_ambienceSmoothed * 0.42F;
        left = left * (1.0F - wet * 0.30F) + wetLeft * wet;
        right = right * (1.0F - wet * 0.30F) + wetRight * wet;

        m_widthSmoothed += (widthTarget - m_widthSmoothed) * widthSmoothing;
        const float mid = (left + right) * 0.5F;
        const float side = (left - right) * 0.5F * m_widthSmoothed;
        left = mid + side;
        right = mid - side;

        m_outputGainSmoothed += (outputGainTarget - m_outputGainSmoothed) * outputSmoothing;
        left *= m_outputGainSmoothed;
        right *= m_outputGainSmoothed;

        // 0.75 ms look-ahead: the pending frame is limited using the peak in
        // the pending window plus the current future sample.
        if (m_limiterCount < m_limiterDelayLength) {
            m_limiterDelayLeft[m_limiterPosition] = left;
            m_limiterDelayRight[m_limiterPosition] = right;
            ++m_limiterCount;
            samples[frame * 2U] = 0.0F;
            samples[frame * 2U + 1U] = 0.0F;
            continue;
        }

        float futurePeak = std::max(std::abs(left), std::abs(right));
        for (std::size_t i = 0; i < m_limiterDelayLength; ++i) {
            futurePeak = std::max(futurePeak, std::abs(m_limiterDelayLeft[i]));
            futurePeak = std::max(futurePeak, std::abs(m_limiterDelayRight[i]));
        }

        const float wantedGain = futurePeak > LimiterCeiling
            ? LimiterCeiling / futurePeak : 1.0F;
        if (wantedGain < m_limiterGain) {
            m_limiterGain = wantedGain;
        } else {
            const float release = smoothingCoefficient(rate, limiterReleaseMs);
            m_limiterGain += (1.0F - m_limiterGain) * release;
        }

        const float outputLeft = m_limiterDelayLeft[m_limiterPosition] * m_limiterGain;
        const float outputRight = m_limiterDelayRight[m_limiterPosition] * m_limiterGain;
        m_limiterDelayLeft[m_limiterPosition] = left;
        m_limiterDelayRight[m_limiterPosition] = right;
        m_limiterPosition = (m_limiterPosition + 1U) % m_limiterDelayLength;

        samples[frame * 2U] = std::clamp(outputLeft, -0.999F, 0.999F);
        samples[frame * 2U + 1U] = std::clamp(outputRight, -0.999F, 0.999F);
    }
}
