#pragma once

#include "DspProcessor.h"

#include <pipewire/pipewire.h>
#include <pipewire/extensions/metadata.h>

#include <QString>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

class PipeWireBackend final
{
public:
    explicit PipeWireBackend(DspProcessor &processor);
    ~PipeWireBackend();

    PipeWireBackend(const PipeWireBackend &) = delete;
    PipeWireBackend &operator=(const PipeWireBackend &) = delete;

    bool start(QString &errorMessage);
    void stop();

    bool isRunning() const noexcept { return m_running; }
    QString outputDescription() const;
    std::uint32_t sampleRate() const noexcept;
    std::uint32_t outputSampleRate() const noexcept;
    std::uint64_t underrunFrames() const noexcept;
    std::uint64_t overrunFrames() const noexcept;
    std::uint64_t bufferStarvationEvents() const noexcept;

private:
    static constexpr const char *VirtualSinkName = "soundly_virtual";
    static constexpr const char *OutputStreamName = "soundly-output";
    // 2048 stereo frames at 48 kHz: enough for several graph quanta,
    // while bounding the worst-case queued audio to roughly 43 ms.
    static constexpr std::size_t RingCapacity = 1U << 12U;
    static constexpr std::size_t ProcessChunkSamples = 4096;

    struct TargetMetadata
    {
        bool present{false};
        std::string value;
        std::string type;
    };

    struct SinkInfo
    {
        std::uint32_t id{SPA_ID_INVALID};
        int priority{0};
        bool isVirtual{false};
        std::string description;
    };

    class FloatRingBuffer
    {
    public:
        std::size_t push(const float *data, std::size_t count) noexcept;
        std::size_t pop(float *data, std::size_t count) noexcept;
        void clear() noexcept;
    private:
        std::array<float, RingCapacity> m_data{};
        std::atomic<std::uint64_t> m_write{0};
        std::atomic<std::uint64_t> m_read{0};
    };

public:
    // C callbacks are public so PipeWire's static event tables can reference them.
    static void coreDoneCallback(void *userdata, std::uint32_t id, int sequence);
    static void coreErrorCallback(void *userdata, std::uint32_t id, int sequence,
                                  int result, const char *message);
    static void registryGlobalCallback(void *userdata, std::uint32_t id,
                                       std::uint32_t permissions, const char *type,
                                       std::uint32_t version, const spa_dict *properties);
    static void registryRemoveCallback(void *userdata, std::uint32_t id);
    static int metadataPropertyCallback(void *userdata, std::uint32_t subject,
                                        const char *key, const char *type, const char *value);
    static void sinkStateCallback(void *userdata, pw_stream_state oldState,
                                  pw_stream_state state, const char *error);
    static void outputStateCallback(void *userdata, pw_stream_state oldState,
                                    pw_stream_state state, const char *error);
    static void sinkParamCallback(void *userdata, std::uint32_t id, const spa_pod *parameter);
    static void outputParamCallback(void *userdata, std::uint32_t id, const spa_pod *parameter);
    static void sinkProcessCallback(void *userdata);
    static void outputProcessCallback(void *userdata);

private:
    bool waitForCoreSync();
    bool waitForStreamReady(pw_stream *stream);
    bool bindDefaultMetadata();
    bool resolveOriginalOutput(QString &errorMessage);
    bool createStreams(QString &errorMessage);
    bool routeExistingStreams(QString &errorMessage);
    bool setMetadata(std::uint32_t subject, const char *key,
                     const char *type, const char *value);
    void restoreMetadata() noexcept;
    void cleanupLocked() noexcept;
    void processSinkBuffer() noexcept;
    void fillOutputBuffer() noexcept;
    void handleRegistryNode(std::uint32_t id, const spa_dict *properties);
    void routeNewStream(std::uint32_t id);

    DspProcessor &m_processor;

    pw_thread_loop *m_loop{nullptr};
    pw_context *m_context{nullptr};
    pw_core *m_core{nullptr};
    pw_registry *m_registry{nullptr};
    pw_metadata *m_metadata{nullptr};
    pw_stream *m_virtualSink{nullptr};
    pw_stream *m_outputStream{nullptr};

    spa_hook m_coreListener{};
    spa_hook m_registryListener{};
    spa_hook m_metadataListener{};

    std::map<std::string, SinkInfo> m_audioSinks;
    std::vector<std::uint32_t> m_streamNodeIds;
    std::map<std::uint32_t, TargetMetadata> m_previousTargets;

    std::string m_originalSinkName;
    std::string m_originalSinkDescription;
    std::string m_originalRuntimeSinkValue;
    std::string m_originalConfiguredSinkValue;
    std::string m_currentRuntimeSinkValue;
    std::string m_currentConfiguredSinkValue;

    std::uint32_t m_originalSinkId{SPA_ID_INVALID};
    std::uint32_t m_virtualSinkId{SPA_ID_INVALID};
    std::int32_t m_lastCoreDone{-1};
    std::int32_t m_coreError{0};

    FloatRingBuffer m_ring;
    std::array<float, ProcessChunkSamples> m_processBuffer{};

    std::atomic<std::uint32_t> m_sampleRate{48000};
    std::atomic<std::uint32_t> m_outputSampleRate{48000};
    std::atomic<std::uint64_t> m_underrunFrames{0};
    std::atomic<std::uint64_t> m_overrunFrames{0};
    std::atomic<std::uint64_t> m_bufferStarvationEvents{0};

    bool m_metadataReady{false};
    bool m_routeStarted{false};
    bool m_running{false};
    bool m_stopping{false};
};
