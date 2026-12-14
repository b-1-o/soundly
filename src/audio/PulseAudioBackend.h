#pragma once

#include "DspProcessor.h"

#include <pulse/pulseaudio.h>
#include <QString>

#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

class PulseAudioBackend final
{
public:
    explicit PulseAudioBackend(DspProcessor &processor);
    ~PulseAudioBackend();

    PulseAudioBackend(const PulseAudioBackend &) = delete;
    PulseAudioBackend &operator=(const PulseAudioBackend &) = delete;

    bool start(QString &errorMessage);
    void stop();
    bool isRunning() const noexcept { return m_running; }
    QString outputDescription() const;

private:
    static constexpr const char *VirtualSinkName = "soundly_virtual";
    static constexpr std::size_t RingCapacity = 1U << 16U;
    static constexpr std::size_t ProcessChunkSamples = 4096;

    class FloatRingBuffer
    {
    public:
        void push(const float *data, std::size_t count) noexcept;
        std::size_t pop(float *data, std::size_t count) noexcept;
    private:
        std::array<float, RingCapacity> m_data{};
        std::atomic<std::uint64_t> m_write{0};
        std::atomic<std::uint64_t> m_read{0};
    };

    static void contextStateCallback(pa_context *context, void *userdata);
    static void streamStateCallback(pa_stream *stream, void *userdata);
    static void operationStateCallback(pa_operation *operation, void *userdata);
    static void serverInfoCallback(pa_context *context, const pa_server_info *info, void *userdata);
    static void sinkInfoCallback(pa_context *context, const pa_sink_info *info, int eol, void *userdata);
    static void moduleCallback(pa_context *context, std::uint32_t index, void *userdata);
    static void sinkInputListCallback(pa_context *context, const pa_sink_input_info *info, int eol, void *userdata);
    static void recordReadCallback(pa_stream *stream, std::size_t bytes, void *userdata);
    static void playbackWriteCallback(pa_stream *stream, std::size_t bytes, void *userdata);

    bool waitForContextReady();
    bool waitForOperation(pa_operation *operation);
    bool waitForStreamReady(pa_stream *stream);
    bool querySinkIndex(const char *name, std::uint32_t &index);
    bool moveSinkInputs(std::uint32_t targetSink, bool onlyFromVirtual);
    bool setDefaultSink(const char *name);
    void processCaptured(const void *data, std::size_t bytes) noexcept;

    DspProcessor &m_processor;
    pa_threaded_mainloop *m_loop{nullptr};
    pa_context *m_context{nullptr};
    pa_stream *m_recordStream{nullptr};
    pa_stream *m_playbackStream{nullptr};
    std::uint32_t m_moduleIndex{PA_INVALID_INDEX};
    std::uint32_t m_originalSinkIndex{PA_INVALID_INDEX};
    std::uint32_t m_virtualSinkIndex{PA_INVALID_INDEX};
    std::string m_originalSinkName;
    std::string m_originalSinkDescription;
    FloatRingBuffer m_ring;
    std::array<float, ProcessChunkSamples> m_processBuffer{};
    bool m_defaultChanged{false};
    bool m_running{false};
    bool m_collectVirtualOnly{false};
    std::vector<std::pair<std::uint32_t, std::uint32_t>> m_sinkInputRoutes;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> m_selectedSinkInputs;
};
