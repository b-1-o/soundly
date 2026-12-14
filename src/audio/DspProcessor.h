#pragma once

#include <array>
#include <atomic>
#include <cstddef>

class DspProcessor final
{
public:
    static constexpr std::size_t EqBandCount = 10;

    DspProcessor();

    void setEqBand(std::size_t index, float gainDb) noexcept;
    void setBass(float amount) noexcept;
    void setClarity(float amount) noexcept;
    void setAmbience(float amount) noexcept;
    void setWidth(float amount) noexcept;
    void setMasterGain(float gainDb) noexcept;
    void setLeveling(float amount) noexcept;
    void setDynamicBoost(float amount) noexcept;

    // Interleaved stereo float32. No memory allocation or locks in the audio callback.
    void process(float *samples, std::size_t frames) noexcept;

private:
    struct Biquad
    {
        double b0{1.0};
        double b1{0.0};
        double b2{0.0};
        double a1{0.0};
        double a2{0.0};
        double z1Left{0.0};
        double z2Left{0.0};
        double z1Right{0.0};
        double z2Right{0.0};

        void configurePeaking(double sampleRate, double frequency, double q, double gainDb) noexcept;
        float processLeft(float input) noexcept;
        float processRight(float input) noexcept;
    };

    static constexpr double SampleRate = 48000.0;
    static constexpr std::size_t DelaySize = 8192;

    std::array<std::atomic<float>, EqBandCount> m_eqGain{};
    std::array<float, EqBandCount> m_lastEqGain{};
    std::array<Biquad, EqBandCount> m_eq{};
    Biquad m_bassFilter{};

    std::atomic<float> m_bass{0.0F};
    std::atomic<float> m_clarity{0.0F};
    std::atomic<float> m_ambience{0.0F};
    std::atomic<float> m_width{0.0F};
    std::atomic<float> m_masterGainDb{0.0F};
    std::atomic<float> m_leveling{0.0F};
    std::atomic<float> m_dynamicBoost{0.0F};

    std::array<float, DelaySize> m_delayLeft{};
    std::array<float, DelaySize> m_delayRight{};
    std::size_t m_delayPosition{0};

    float m_trebleLowLeft{0.0F};
    float m_trebleLowRight{0.0F};
    float m_levelingGain{1.0F};
    float m_limiterGain{1.0F};
};
