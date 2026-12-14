#include "PipeWireBackend.h"

#include <spa/param/audio/format-utils.h>
#include <spa/utils/result.h>

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <utility>

namespace
{
constexpr const char *RuntimeDefaultSinkKey = "default.audio.sink";
constexpr const char *ConfiguredDefaultSinkKey = "default.configured.audio.sink";
constexpr const char *TargetObjectKey = "target.object";
constexpr const char *JsonMetadataType = "Spa:String:JSON";
constexpr const char *StringMetadataType = "Spa:String";

const pw_core_events CoreEvents = [] {
    pw_core_events events{};
    events.version = PW_VERSION_CORE_EVENTS;
    events.done = &PipeWireBackend::coreDoneCallback;
    events.error = &PipeWireBackend::coreErrorCallback;
    return events;
}();

const pw_registry_events RegistryEvents = [] {
    pw_registry_events events{};
    events.version = PW_VERSION_REGISTRY_EVENTS;
    events.global = &PipeWireBackend::registryGlobalCallback;
    events.global_remove = &PipeWireBackend::registryRemoveCallback;
    return events;
}();

const pw_metadata_events MetadataEvents = [] {
    pw_metadata_events events{};
    events.version = PW_VERSION_METADATA_EVENTS;
    events.property = &PipeWireBackend::metadataPropertyCallback;
    return events;
}();

const pw_stream_events SinkStreamEvents = [] {
    pw_stream_events events{};
    events.version = PW_VERSION_STREAM_EVENTS;
    events.state_changed = &PipeWireBackend::sinkStateCallback;
    events.param_changed = &PipeWireBackend::sinkParamCallback;
    events.process = &PipeWireBackend::sinkProcessCallback;
    return events;
}();

const pw_stream_events OutputStreamEvents = [] {
    pw_stream_events events{};
    events.version = PW_VERSION_STREAM_EVENTS;
    events.state_changed = &PipeWireBackend::outputStateCallback;
    events.param_changed = &PipeWireBackend::outputParamCallback;
    events.process = &PipeWireBackend::outputProcessCallback;
    return events;
}();

std::string jsonSinkName(const std::string &json)
{
    if (json.empty())
        return {};

    const QByteArray data(json.data(), static_cast<qsizetype>(json.size()));
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return {};

    return document.object().value(QStringLiteral("name")).toString().toStdString();
}

std::string sinkJson(const char *name)
{
    return std::string("{\"name\":\"") + name + "\"}";
}

bool streamStateIsReady(pw_stream_state state)
{
    return state == PW_STREAM_STATE_PAUSED || state == PW_STREAM_STATE_STREAMING;
}
}

PipeWireBackend::PipeWireBackend(DspProcessor &processor)
    : m_processor(processor)
{
}

PipeWireBackend::~PipeWireBackend()
{
    stop();
}

std::size_t PipeWireBackend::FloatRingBuffer::push(const float *data, std::size_t count) noexcept
{
    const auto write = m_write.load(std::memory_order_relaxed);
    const auto read = m_read.load(std::memory_order_acquire);
    const std::size_t used = static_cast<std::size_t>(write - read);
    const std::size_t available = used >= RingCapacity ? 0 : RingCapacity - used;
    const std::size_t accepted = std::min(count, available);

    for (std::size_t i = 0; i < accepted; ++i)
        m_data[static_cast<std::size_t>(write + i) & (RingCapacity - 1U)] = data[i];

    m_write.store(write + accepted, std::memory_order_release);
    return accepted;
}

std::size_t PipeWireBackend::FloatRingBuffer::pop(float *data, std::size_t count) noexcept
{
    const auto read = m_read.load(std::memory_order_relaxed);
    const auto write = m_write.load(std::memory_order_acquire);
    const std::size_t available = static_cast<std::size_t>(write - read);
    const std::size_t taken = std::min(count, available);

    for (std::size_t i = 0; i < taken; ++i)
        data[i] = m_data[static_cast<std::size_t>(read + i) & (RingCapacity - 1U)];

    m_read.store(read + taken, std::memory_order_release);
    return taken;
}

void PipeWireBackend::FloatRingBuffer::clear() noexcept
{
    m_read.store(0, std::memory_order_relaxed);
    m_write.store(0, std::memory_order_relaxed);
}

void PipeWireBackend::coreDoneCallback(void *userdata, std::uint32_t, int sequence)
{
    auto *self = static_cast<PipeWireBackend *>(userdata);
    self->m_lastCoreDone = std::max(self->m_lastCoreDone, sequence);
    pw_thread_loop_signal(self->m_loop, false);
}

void PipeWireBackend::coreErrorCallback(void *userdata, std::uint32_t id, int,
                                        int result, const char *)
{
    auto *self = static_cast<PipeWireBackend *>(userdata);
    if (id == PW_ID_CORE)
        self->m_coreError = result < 0 ? result : -result;
    pw_thread_loop_signal(self->m_loop, false);
}

void PipeWireBackend::registryGlobalCallback(void *userdata, std::uint32_t id,
                                             std::uint32_t, const char *type,
                                             std::uint32_t version,
                                             const spa_dict *properties)
{
    auto *self = static_cast<PipeWireBackend *>(userdata);
    if (type == nullptr)
        return;

    if (spa_streq(type, PW_TYPE_INTERFACE_Node)) {
        self->handleRegistryNode(id, properties);
        return;
    }

    if (!spa_streq(type, PW_TYPE_INTERFACE_Metadata) || properties == nullptr || self->m_metadata)
        return;

    const char *metadataName = spa_dict_lookup(properties, PW_KEY_METADATA_NAME);
    if (metadataName == nullptr || !spa_streq(metadataName, "default"))
        return;

    (void)version;
    self->m_metadata = static_cast<pw_metadata *>(
        pw_registry_bind(self->m_registry, id, type, PW_VERSION_METADATA, 0));
    if (self->m_metadata == nullptr)
        return;

    pw_metadata_add_listener(self->m_metadata, &self->m_metadataListener,
                             &MetadataEvents, self);
    self->m_metadataReady = true;
}

void PipeWireBackend::registryRemoveCallback(void *userdata, std::uint32_t id)
{
    auto *self = static_cast<PipeWireBackend *>(userdata);

    for (auto it = self->m_audioSinks.begin(); it != self->m_audioSinks.end();) {
        if (it->second.id == id)
            it = self->m_audioSinks.erase(it);
        else
            ++it;
    }

    self->m_streamNodeIds.erase(
        std::remove(self->m_streamNodeIds.begin(), self->m_streamNodeIds.end(), id),
        self->m_streamNodeIds.end());
    self->m_previousTargets.erase(id);

    if (self->m_virtualSinkId == id)
        self->m_virtualSinkId = SPA_ID_INVALID;
    if (self->m_originalSinkId == id)
        self->m_originalSinkId = SPA_ID_INVALID;

    pw_thread_loop_signal(self->m_loop, false);
}

int PipeWireBackend::metadataPropertyCallback(void *userdata, std::uint32_t subject,
                                               const char *key, const char *type,
                                               const char *value)
{
    auto *self = static_cast<PipeWireBackend *>(userdata);
    if (key == nullptr)
        return 0;

    if (subject == 0 && spa_streq(key, RuntimeDefaultSinkKey)) {
        self->m_currentRuntimeSinkValue = value ? value : "";
        if (!self->m_routeStarted)
            self->m_originalRuntimeSinkValue = self->m_currentRuntimeSinkValue;
    } else if (subject == 0 && spa_streq(key, ConfiguredDefaultSinkKey)) {
        self->m_currentConfiguredSinkValue = value ? value : "";
        if (!self->m_routeStarted)
            self->m_originalConfiguredSinkValue = self->m_currentConfiguredSinkValue;
    } else if (subject != 0 && spa_streq(key, TargetObjectKey) &&
               !self->m_routeStarted && !self->m_previousTargets.contains(subject)) {
        TargetMetadata previous;
        previous.present = value != nullptr;
        previous.value = value ? value : "";
        previous.type = type ? type : StringMetadataType;
        self->m_previousTargets.emplace(subject, std::move(previous));
    }

    pw_thread_loop_signal(self->m_loop, false);
    return 0;
}

void PipeWireBackend::sinkStateCallback(void *userdata, pw_stream_state, pw_stream_state, const char *)
{
    auto *self = static_cast<PipeWireBackend *>(userdata);
    pw_thread_loop_signal(self->m_loop, false);
}

void PipeWireBackend::outputStateCallback(void *userdata, pw_stream_state, pw_stream_state, const char *)
{
    auto *self = static_cast<PipeWireBackend *>(userdata);
    pw_thread_loop_signal(self->m_loop, false);
}

void PipeWireBackend::sinkParamCallback(void *userdata, std::uint32_t id, const spa_pod *parameter)
{
    auto *self = static_cast<PipeWireBackend *>(userdata);
    if (parameter == nullptr || id != SPA_PARAM_Format)
        return;

    std::uint32_t mediaType{};
    std::uint32_t mediaSubtype{};
    spa_audio_info_raw audioInfo{};
    if (spa_format_parse(parameter, &mediaType, &mediaSubtype) < 0 ||
        mediaType != SPA_MEDIA_TYPE_audio || mediaSubtype != SPA_MEDIA_SUBTYPE_raw ||
        spa_format_audio_raw_parse(parameter, &audioInfo) < 0)
        return;

    if (audioInfo.rate >= 22050 && audioInfo.rate <= 192000) {
        self->m_sampleRate.store(audioInfo.rate, std::memory_order_relaxed);
        self->m_processor.setSampleRate(audioInfo.rate);
    }
}

void PipeWireBackend::outputParamCallback(void *userdata, std::uint32_t id, const spa_pod *parameter)
{
    auto *self = static_cast<PipeWireBackend *>(userdata);
    if (parameter == nullptr || id != SPA_PARAM_Format)
        return;

    std::uint32_t mediaType{};
    std::uint32_t mediaSubtype{};
    spa_audio_info_raw audioInfo{};
    if (spa_format_parse(parameter, &mediaType, &mediaSubtype) < 0 ||
        mediaType != SPA_MEDIA_TYPE_audio || mediaSubtype != SPA_MEDIA_SUBTYPE_raw ||
        spa_format_audio_raw_parse(parameter, &audioInfo) < 0)
        return;

    if (audioInfo.rate >= 22050 && audioInfo.rate <= 192000)
        self->m_outputSampleRate.store(audioInfo.rate, std::memory_order_relaxed);
}

void PipeWireBackend::sinkProcessCallback(void *userdata)
{
    static_cast<PipeWireBackend *>(userdata)->processSinkBuffer();
}

void PipeWireBackend::outputProcessCallback(void *userdata)
{
    static_cast<PipeWireBackend *>(userdata)->fillOutputBuffer();
}

bool PipeWireBackend::waitForCoreSync()
{
    if (m_core == nullptr || m_loop == nullptr)
        return false;

    const int sequence = pw_core_sync(m_core, PW_ID_CORE, 0);
    if (sequence < 0)
        return false;

    while (m_lastCoreDone < sequence && m_coreError == 0)
        pw_thread_loop_wait(m_loop);

    return m_coreError == 0;
}

bool PipeWireBackend::waitForStreamReady(pw_stream *stream)
{
    if (stream == nullptr)
        return false;

    for (;;) {
        const pw_stream_state state = pw_stream_get_state(stream, nullptr);
        if (streamStateIsReady(state))
            return true;
        if (state == PW_STREAM_STATE_ERROR || state == PW_STREAM_STATE_UNCONNECTED)
            return false;
        pw_thread_loop_wait(m_loop);
    }
}

bool PipeWireBackend::bindDefaultMetadata()
{
    if (!waitForCoreSync())
        return false;
    if (!m_metadataReady || m_metadata == nullptr)
        return false;
    return waitForCoreSync();
}

bool PipeWireBackend::resolveOriginalOutput(QString &errorMessage)
{
    const auto findPhysicalSink = [this](const std::string &metadataValue) {
        const std::string name = jsonSinkName(metadataValue);
        if (name.empty() || name == VirtualSinkName)
            return m_audioSinks.end();

        const auto found = m_audioSinks.find(name);
        if (found == m_audioSinks.end() || found->second.isVirtual)
            return m_audioSinks.end();

        return found;
    };

    // Prefer the currently effective runtime target. If it is a stale
    // Soundly node, try the user's configured physical default before using
    // the session-priority fallback.
    auto sink = findPhysicalSink(m_currentRuntimeSinkValue);
    if (sink == m_audioSinks.end())
        sink = findPhysicalSink(m_currentConfiguredSinkValue);

    if (sink == m_audioSinks.end()) {
        for (auto candidate = m_audioSinks.begin(); candidate != m_audioSinks.end(); ++candidate) {
            if (candidate->second.isVirtual || candidate->first == VirtualSinkName)
                continue;

            if (sink == m_audioSinks.end() ||
                candidate->second.priority > sink->second.priority)
                sink = candidate;
        }
    }

    if (sink == m_audioSinks.end()) {
        errorMessage = QStringLiteral("No physical PipeWire audio output is available.");
        return false;
    }

    m_originalSinkName = sink->first;
    m_originalSinkId = sink->second.id;
    m_originalSinkDescription = sink->second.description.empty()
        ? m_originalSinkName : sink->second.description;

    const std::string fallbackValue = sinkJson(m_originalSinkName.c_str());
    const auto sanitizePreviousDefault = [this, &fallbackValue](const std::string &value) {
        if (value.empty())
            return value;

        const std::string name = jsonSinkName(value);
        const auto existing = m_audioSinks.find(name);
        if (existing != m_audioSinks.end() && !existing->second.isVirtual &&
            name != VirtualSinkName)
            return value;

        return fallbackValue;
    };

    m_originalRuntimeSinkValue = sanitizePreviousDefault(m_currentRuntimeSinkValue);
    m_originalConfiguredSinkValue = sanitizePreviousDefault(m_currentConfiguredSinkValue);
    return true;
}

bool PipeWireBackend::createStreams(QString &errorMessage)
{
    pw_properties *sinkProperties = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Audio",
        PW_KEY_MEDIA_CATEGORY, "Playback",
        PW_KEY_MEDIA_ROLE, "Music",
        PW_KEY_MEDIA_CLASS, "Audio/Sink",
        PW_KEY_NODE_NAME, VirtualSinkName,
        PW_KEY_NODE_DESCRIPTION, "Soundly Virtual Output",
        PW_KEY_NODE_VIRTUAL, "true",
        PW_KEY_NODE_LATENCY, "128/48000",
        PW_KEY_APP_NAME, "Soundly",
        nullptr);

    if (sinkProperties == nullptr) {
        errorMessage = QStringLiteral("Could not allocate the Soundly virtual sink properties.");
        return false;
    }

    m_virtualSink = pw_stream_new_simple(
        pw_thread_loop_get_loop(m_loop), "Soundly Virtual Sink",
        sinkProperties, &SinkStreamEvents, this);
    if (m_virtualSink == nullptr) {
        errorMessage = QStringLiteral("Could not create the native PipeWire virtual sink.");
        return false;
    }

    pw_properties *outputProperties = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Audio",
        PW_KEY_MEDIA_CATEGORY, "Playback",
        PW_KEY_MEDIA_ROLE, "Music",
        PW_KEY_MEDIA_CLASS, "Stream/Output/Audio",
        PW_KEY_NODE_NAME, OutputStreamName,
        PW_KEY_NODE_DESCRIPTION, "Soundly Processed Output",
        PW_KEY_TARGET_OBJECT, m_originalSinkName.c_str(),
        PW_KEY_NODE_LATENCY, "128/48000",
        PW_KEY_APP_NAME, "Soundly",
        nullptr);

    if (outputProperties == nullptr) {
        errorMessage = QStringLiteral("Could not allocate the physical output stream properties.");
        return false;
    }

    m_outputStream = pw_stream_new_simple(
        pw_thread_loop_get_loop(m_loop), "Soundly Physical Output",
        outputProperties, &OutputStreamEvents, this);
    if (m_outputStream == nullptr) {
        errorMessage = QStringLiteral("Could not create the native PipeWire playback stream.");
        return false;
    }

    std::uint8_t formatBuffer[1024]{};
    spa_pod_builder builder = SPA_POD_BUILDER_INIT(formatBuffer, sizeof(formatBuffer));
    const spa_audio_info_raw audioFormat = SPA_AUDIO_INFO_RAW_INIT(
        .format = SPA_AUDIO_FORMAT_F32,
        .channels = 2,
        .position = {SPA_AUDIO_CHANNEL_FL, SPA_AUDIO_CHANNEL_FR}
    );
    const spa_pod *formatParameters[1]{
        spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &audioFormat)
    };

    if (formatParameters[0] == nullptr) {
        errorMessage = QStringLiteral("Could not build the PipeWire audio format.");
        return false;
    }

    const auto streamFlags = static_cast<pw_stream_flags>(
        PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS);

    if (pw_stream_connect(m_virtualSink, PW_DIRECTION_INPUT, PW_ID_ANY,
                          streamFlags, formatParameters, 1) < 0) {
        errorMessage = QStringLiteral("Could not register Soundly as a PipeWire audio sink.");
        return false;
    }

    const auto outputFlags = static_cast<pw_stream_flags>(
        PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS);

    if (pw_stream_connect(m_outputStream, PW_DIRECTION_OUTPUT, m_originalSinkId,
                          outputFlags, formatParameters, 1) < 0) {
        errorMessage = QStringLiteral("Could not connect Soundly to the original physical output.");
        return false;
    }

    if (!waitForStreamReady(m_virtualSink) || !waitForStreamReady(m_outputStream)) {
        errorMessage = QStringLiteral("PipeWire could not activate both Soundly audio streams.");
        return false;
    }

    if (!waitForCoreSync()) {
        errorMessage = QStringLiteral("PipeWire did not complete virtual sink registration.");
        return false;
    }

    if (m_virtualSinkId == SPA_ID_INVALID)
        m_virtualSinkId = pw_stream_get_node_id(m_virtualSink);

    if (m_virtualSinkId == SPA_ID_INVALID) {
        errorMessage = QStringLiteral("PipeWire did not assign an ID to the Soundly virtual sink.");
        return false;
    }

    return true;
}

bool PipeWireBackend::setMetadata(std::uint32_t subject, const char *key,
                                  const char *type, const char *value)
{
    if (m_metadata == nullptr)
        return false;
    return pw_metadata_set_property(m_metadata, subject, key, type, value) >= 0;
}

bool PipeWireBackend::routeExistingStreams(QString &errorMessage)
{
    m_routeStarted = true;

    for (const std::uint32_t streamId : m_streamNodeIds) {
        if (streamId == SPA_ID_INVALID)
            continue;
        if (!m_previousTargets.contains(streamId))
            m_previousTargets.emplace(streamId, TargetMetadata{});
        if (!setMetadata(streamId, TargetObjectKey, StringMetadataType,
                         VirtualSinkName)) {
            errorMessage = QStringLiteral("WirePlumber did not allow an existing audio stream to be routed through Soundly.");
            return false;
        }
    }

    const std::string value = sinkJson(VirtualSinkName);
    if (!setMetadata(0, RuntimeDefaultSinkKey, JsonMetadataType, value.c_str())) {
        errorMessage = QStringLiteral("Could not set Soundly as the runtime default audio output.");
        return false;
    }
    if (!setMetadata(0, ConfiguredDefaultSinkKey, JsonMetadataType, value.c_str())) {
        errorMessage = QStringLiteral("Could not update the configured default audio output.");
        return false;
    }

    if (!waitForCoreSync()) {
        errorMessage = QStringLiteral("PipeWire did not acknowledge the audio routing changes.");
        return false;
    }

    m_routeStarted = true;
    return true;
}

void PipeWireBackend::restoreMetadata() noexcept
{
    if (!m_routeStarted || m_metadata == nullptr)
        return;

    for (const auto &[streamId, previous] : m_previousTargets) {
        if (previous.present) {
            pw_metadata_set_property(m_metadata, streamId, TargetObjectKey,
                                     previous.type.c_str(), previous.value.c_str());
        } else {
            pw_metadata_set_property(m_metadata, streamId, TargetObjectKey, nullptr, nullptr);
        }
    }

    const std::string soundlyValue = sinkJson(VirtualSinkName);
    if (m_currentRuntimeSinkValue == soundlyValue) {
        if (m_originalRuntimeSinkValue.empty()) {
            pw_metadata_set_property(m_metadata, 0, RuntimeDefaultSinkKey, nullptr, nullptr);
        } else {
            pw_metadata_set_property(m_metadata, 0, RuntimeDefaultSinkKey,
                                     JsonMetadataType, m_originalRuntimeSinkValue.c_str());
        }
    }

    if (m_currentConfiguredSinkValue == soundlyValue) {
        if (m_originalConfiguredSinkValue.empty()) {
            pw_metadata_set_property(m_metadata, 0, ConfiguredDefaultSinkKey, nullptr, nullptr);
        } else {
            pw_metadata_set_property(m_metadata, 0, ConfiguredDefaultSinkKey,
                                     JsonMetadataType, m_originalConfiguredSinkValue.c_str());
        }
    }

    waitForCoreSync();
    m_routeStarted = false;
}

void PipeWireBackend::handleRegistryNode(std::uint32_t id, const spa_dict *properties)
{
    if (properties == nullptr)
        return;

    const char *nodeName = spa_dict_lookup(properties, PW_KEY_NODE_NAME);
    const char *mediaClass = spa_dict_lookup(properties, PW_KEY_MEDIA_CLASS);
    if (nodeName == nullptr || mediaClass == nullptr)
        return;

    if (spa_streq(mediaClass, "Audio/Sink")) {
        SinkInfo sink;
        sink.id = id;
        sink.description = spa_dict_lookup(properties, PW_KEY_NODE_DESCRIPTION)
            ? spa_dict_lookup(properties, PW_KEY_NODE_DESCRIPTION) : nodeName;
        const char *priority = spa_dict_lookup(properties, "priority.session");
        if (priority != nullptr)
            sink.priority = static_cast<int>(std::strtol(priority, nullptr, 10));
        const char *virtualValue = spa_dict_lookup(properties, PW_KEY_NODE_VIRTUAL);
        sink.isVirtual = virtualValue != nullptr && spa_streq(virtualValue, "true");
        m_audioSinks[nodeName] = std::move(sink);
        if (spa_streq(nodeName, VirtualSinkName))
            m_virtualSinkId = id;
        if (spa_streq(nodeName, m_originalSinkName.c_str()))
            m_originalSinkId = id;
        return;
    }

    if (!spa_streq(mediaClass, "Stream/Output/Audio") ||
        spa_streq(nodeName, OutputStreamName))
        return;

    if (std::find(m_streamNodeIds.begin(), m_streamNodeIds.end(), id) == m_streamNodeIds.end())
        m_streamNodeIds.push_back(id);

    if (m_routeStarted && m_virtualSinkId != SPA_ID_INVALID) {
        TargetMetadata previous;
        const char *originalTarget = spa_dict_lookup(properties, TargetObjectKey);
        if (originalTarget != nullptr) {
            previous.present = true;
            previous.value = originalTarget;
            previous.type = StringMetadataType;
        }
        m_previousTargets.try_emplace(id, std::move(previous));
        routeNewStream(id);
    }
}

void PipeWireBackend::routeNewStream(std::uint32_t id)
{
    if (m_metadata == nullptr || id == SPA_ID_INVALID)
        return;

    if (!m_previousTargets.contains(id))
        m_previousTargets.emplace(id, TargetMetadata{});

    setMetadata(id, TargetObjectKey, StringMetadataType, VirtualSinkName);
}

bool PipeWireBackend::start(QString &errorMessage)
{
    if (m_running)
        return true;

    pw_init(nullptr, nullptr);

    m_loop = pw_thread_loop_new("soundly-pipewire", nullptr);
    if (m_loop == nullptr) {
        errorMessage = QStringLiteral("Could not create a PipeWire thread loop.");
        pw_deinit();
        return false;
    }

    if (pw_thread_loop_start(m_loop) < 0) {
        errorMessage = QStringLiteral("Could not start the PipeWire thread loop.");
        pw_thread_loop_destroy(m_loop);
        m_loop = nullptr;
        pw_deinit();
        return false;
    }

    pw_thread_loop_lock(m_loop);

    m_context = pw_context_new(pw_thread_loop_get_loop(m_loop),
                               pw_properties_new(PW_KEY_APP_NAME, "Soundly", nullptr), 0);
    if (m_context == nullptr) {
        errorMessage = QStringLiteral("Could not create the PipeWire context.");
        pw_thread_loop_unlock(m_loop);
        stop();
        return false;
    }

    m_core = pw_context_connect(m_context, nullptr, 0);
    if (m_core == nullptr) {
        errorMessage = QStringLiteral("Could not connect to the PipeWire server.");
        pw_thread_loop_unlock(m_loop);
        stop();
        return false;
    }

    pw_core_add_listener(m_core, &m_coreListener, &CoreEvents, this);
    m_registry = pw_core_get_registry(m_core, PW_VERSION_REGISTRY, 0);
    if (m_registry == nullptr) {
        errorMessage = QStringLiteral("Could not access the PipeWire registry.");
        pw_thread_loop_unlock(m_loop);
        stop();
        return false;
    }

    pw_registry_add_listener(m_registry, &m_registryListener, &RegistryEvents, this);

    if (!bindDefaultMetadata()) {
        errorMessage = QStringLiteral("Could not access WirePlumber's default metadata store.");
        pw_thread_loop_unlock(m_loop);
        stop();
        return false;
    }

    if (!resolveOriginalOutput(errorMessage)) {
        pw_thread_loop_unlock(m_loop);
        stop();
        return false;
    }

    if (!createStreams(errorMessage)) {
        pw_thread_loop_unlock(m_loop);
        stop();
        return false;
    }

    if (!routeExistingStreams(errorMessage)) {
        pw_thread_loop_unlock(m_loop);
        stop();
        return false;
    }

    m_stopping = false;
    m_running = true;
    pw_thread_loop_unlock(m_loop);
    return true;
}

void PipeWireBackend::cleanupLocked() noexcept
{
    restoreMetadata();

    if (m_virtualSink != nullptr) {
        pw_stream_disconnect(m_virtualSink);
        pw_stream_destroy(m_virtualSink);
        m_virtualSink = nullptr;
    }

    if (m_outputStream != nullptr) {
        pw_stream_disconnect(m_outputStream);
        pw_stream_destroy(m_outputStream);
        m_outputStream = nullptr;
    }

    if (m_metadata != nullptr) {
        spa_hook_remove(&m_metadataListener);
        pw_proxy_destroy(reinterpret_cast<pw_proxy *>(m_metadata));
        m_metadata = nullptr;
    }

    if (m_registry != nullptr) {
        spa_hook_remove(&m_registryListener);
        pw_proxy_destroy(reinterpret_cast<pw_proxy *>(m_registry));
        m_registry = nullptr;
    }

    if (m_core != nullptr) {
        spa_hook_remove(&m_coreListener);
        pw_core_disconnect(m_core);
        m_core = nullptr;
    }

    if (m_context != nullptr) {
        pw_context_destroy(m_context);
        m_context = nullptr;
    }
}

void PipeWireBackend::stop()
{
    if (m_loop == nullptr) {
        m_running = false;
        return;
    }

    m_stopping = true;
    pw_thread_loop_lock(m_loop);
    cleanupLocked();
    pw_thread_loop_unlock(m_loop);

    pw_thread_loop_stop(m_loop);
    pw_thread_loop_destroy(m_loop);
    m_loop = nullptr;

    m_ring.clear();
    m_audioSinks.clear();
    m_streamNodeIds.clear();
    m_previousTargets.clear();
    m_originalSinkName.clear();
    m_originalSinkDescription.clear();
    m_originalRuntimeSinkValue.clear();
    m_originalConfiguredSinkValue.clear();
    m_currentRuntimeSinkValue.clear();
    m_currentConfiguredSinkValue.clear();
    m_originalSinkId = SPA_ID_INVALID;
    m_virtualSinkId = SPA_ID_INVALID;
    m_lastCoreDone = -1;
    m_coreError = 0;
    m_metadataReady = false;
    m_routeStarted = false;
    m_running = false;
    m_stopping = false;

    pw_deinit();
}

void PipeWireBackend::processSinkBuffer() noexcept
{
    if (m_virtualSink == nullptr)
        return;

    pw_buffer *buffer = pw_stream_dequeue_buffer(m_virtualSink);
    if (buffer == nullptr) {
        m_bufferStarvationEvents.fetch_add(1, std::memory_order_relaxed);
        return;
    }

    spa_buffer *spaBuffer = buffer->buffer;
    if (spaBuffer != nullptr && spaBuffer->n_datas > 0) {
        spa_data &audioData = spaBuffer->datas[0];
        if (audioData.data != nullptr && audioData.chunk != nullptr) {
            constexpr std::size_t expectedStride = sizeof(float) * 2U;
            const std::size_t maxSize = static_cast<std::size_t>(audioData.maxsize);
            const std::size_t offset = std::min(
                static_cast<std::size_t>(audioData.chunk->offset), maxSize);
            const std::size_t availableBytes = std::min(
                static_cast<std::size_t>(audioData.chunk->size), maxSize - offset);
            const std::size_t stride = audioData.chunk->stride > 0
                ? static_cast<std::size_t>(audioData.chunk->stride)
                : expectedStride;
            if (stride == expectedStride) {
                const std::size_t frames = availableBytes / stride;
                const auto *input = reinterpret_cast<const float *>(
                    static_cast<const std::uint8_t *>(audioData.data) + offset);
                std::size_t frameOffset = 0;
                while (frameOffset < frames) {
                    const std::size_t count = std::min(
                        frames - frameOffset, m_processBuffer.size() / 2U);
                    std::copy_n(input + frameOffset * 2U, count * 2U, m_processBuffer.data());
                    m_processor.process(m_processBuffer.data(), count);
                    const std::size_t pushed = m_ring.push(m_processBuffer.data(), count * 2U);
                    if (pushed < count * 2U)
                        m_overrunFrames.fetch_add((count * 2U - pushed) / 2U,
                                                  std::memory_order_relaxed);
                    frameOffset += count;
                }
            }
        }
    }

    pw_stream_queue_buffer(m_virtualSink, buffer);
}

void PipeWireBackend::fillOutputBuffer() noexcept
{
    if (m_outputStream == nullptr)
        return;

    pw_buffer *buffer = pw_stream_dequeue_buffer(m_outputStream);
    if (buffer == nullptr) {
        m_bufferStarvationEvents.fetch_add(1, std::memory_order_relaxed);
        return;
    }

    spa_buffer *spaBuffer = buffer->buffer;
    if (spaBuffer == nullptr || spaBuffer->n_datas == 0) {
        pw_stream_queue_buffer(m_outputStream, buffer);
        return;
    }

    spa_data &audioData = spaBuffer->datas[0];
    if (audioData.data == nullptr || audioData.chunk == nullptr) {
        pw_stream_queue_buffer(m_outputStream, buffer);
        return;
    }

    constexpr std::size_t stride = sizeof(float) * 2U;
    std::size_t frames = audioData.maxsize / stride;
    if (buffer->requested > 0)
        frames = std::min(frames, static_cast<std::size_t>(buffer->requested));

    auto *output = reinterpret_cast<float *>(audioData.data);
    const std::size_t requestedSamples = frames * 2U;
    const std::size_t copiedSamples = m_ring.pop(output, requestedSamples);

    if (copiedSamples < requestedSamples) {
        std::fill(output + copiedSamples, output + requestedSamples, 0.0F);
        m_underrunFrames.fetch_add((requestedSamples - copiedSamples) / 2U,
                                   std::memory_order_relaxed);
    }

    audioData.chunk->offset = 0;
    audioData.chunk->stride = static_cast<std::int32_t>(stride);
    audioData.chunk->size = static_cast<std::uint32_t>(requestedSamples * sizeof(float));
    buffer->size = frames;
    pw_stream_queue_buffer(m_outputStream, buffer);
}

QString PipeWireBackend::outputDescription() const
{
    return QString::fromStdString(m_originalSinkDescription);
}

std::uint32_t PipeWireBackend::sampleRate() const noexcept
{
    return m_sampleRate.load(std::memory_order_relaxed);
}

std::uint32_t PipeWireBackend::outputSampleRate() const noexcept
{
    return m_outputSampleRate.load(std::memory_order_relaxed);
}

std::uint64_t PipeWireBackend::underrunFrames() const noexcept
{
    return m_underrunFrames.load(std::memory_order_relaxed);
}

std::uint64_t PipeWireBackend::overrunFrames() const noexcept
{
    return m_overrunFrames.load(std::memory_order_relaxed);
}

std::uint64_t PipeWireBackend::bufferStarvationEvents() const noexcept
{
    return m_bufferStarvationEvents.load(std::memory_order_relaxed);
}
