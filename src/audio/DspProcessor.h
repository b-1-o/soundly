#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

class DspProcessor final
{
public:
    static constexpr std::size_t EqBandCount = 10;

    DspProcessor();

    void setSampleRate(std::uint32_t sampleRate) noexcept;
    std::uint32_t sampleRate() const noexcept;

    void setEqBand(std::size_t index, float gainDb) noexcept;
    void setBass(float amount) noexcept;
    void setClarity(float amount) noexcept;
    void setAmbience(float amount) noexcept;
    void setWidth(float amount) noexcept;
    void setMasterGain(float gainDb) noexcept;
    void setLeveling(float amount) noexcept;
    void setDynamicBoost(float amount) noexcept;

    // Interleaved stereo float32. No allocation, locks, or system calls in the audio callback.
    void process(float *samples, std::size_t frames) noexcept;

private:
    struct Biquad
    {
        double b0{1.0}, b1{0.0}, b2{0.0}, a1{0.0}, a2{0.0};
        double targetB0{1.0}, targetB1{0.0}, targetB2{0.0}, targetA1{0.0}, targetA2{0.0};
        double z1Left{0.0}, z2Left{0.0}, z1Right{0.0}, z2Right{0.0};

        void configurePeaking(double sampleRate, double frequency, double q, double gainDb) noexcept;
        void configureLowShelf(double sampleRate, double frequency, double gainDb) noexcept;
        void configureHighShelf(double sampleRate, double frequency, double gainDb) noexcept;
        void smooth(double coefficient) noexcept;
        float processLeft(float input) noexcept;
        float processRight(float input) noexcept;
    };

    static constexpr std::size_t ReverbBufferSize = 16384;
    static constexpr std::size_t MaxLimiterDelay = 1024;

    void configureForSampleRate(std::uint32_t sampleRate) noexcept;

    std::atomic<std::uint32_t> m_sampleRate{48000};
    std::uint32_t m_configuredSampleRate{0};

    std::array<std::atomic<float>, EqBandCount> m_eqGain{};
    std::array<float, EqBandCount> m_lastEqGain{};
    std::array<Biquad, EqBandCount> m_eq{};
    Biquad m_bassFilter{};
    Biquad m_clarityFilter{};

    std::atomic<float> m_bass{0.0F};
    std::atomic<float> m_clarity{0.0F};
    std::atomic<float> m_ambience{0.0F};
    std::atomic<float> m_width{0.0F};
    std::atomic<float> m_masterGainDb{0.0F};
    std::atomic<float> m_leveling{0.0F};
    std::atomic<float> m_dynamicBoost{0.0F};

    // Four-line feedback-delay network with independent left/right tuning.
    std::array<std::array<float, ReverbBufferSize>, 4> m_reverbLeft{};
    std::array<std::array<float, ReverbBufferSize>, 4> m_reverbRight{};
    std::array<std::size_t, 4> m_reverbLengthLeft{};
    std::array<std::size_t, 4> m_reverbLengthRight{};
    std::array<std::size_t, 4> m_reverbPositionLeft{};
    std::array<std::size_t, 4> m_reverbPositionRight{};
    std::array<float, 4> m_reverbDampLeft{};
    std::array<float, 4> m_reverbDampRight{};

    // Fixed maximum storage; active delay length follows the negotiated sample rate.
    std::array<float, MaxLimiterDelay> m_limiterDelayLeft{};
    std::array<float, MaxLimiterDelay> m_limiterDelayRight{};
    std::size_t m_limiterDelayLength{36};
    std::size_t m_limiterPosition{0};
    std::size_t m_limiterCount{0};

    float m_trebleLowLeft{0.0F};
    float m_trebleLowRight{0.0F};
    float m_bassLowLeft{0.0F};
    float m_bassLowRight{0.0F};
    float m_levelingGain{1.0F};
    float m_claritySmoothed{0.0F};
    float m_ambienceSmoothed{0.0F};
    float m_widthSmoothed{1.0F};
    float m_outputGainSmoothed{0.8F};
    float m_limiterGain{1.0F};
};
