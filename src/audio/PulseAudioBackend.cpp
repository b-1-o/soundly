#include "PulseAudioBackend.h"

#include <algorithm>

PulseAudioBackend::PulseAudioBackend(DspProcessor &processor)
    : m_processor(processor)
{
}

PulseAudioBackend::~PulseAudioBackend()
{
    stop();
}

void PulseAudioBackend::FloatRingBuffer::push(const float *data, std::size_t count) noexcept
{
    const auto write = m_write.load(std::memory_order_relaxed);
    const auto read = m_read.load(std::memory_order_acquire);
    const std::size_t available = RingCapacity - static_cast<std::size_t>(write - read);
    const std::size_t accepted = std::min(count, available);
    for (std::size_t i = 0; i < accepted; ++i)
        m_data[static_cast<std::size_t>(write + i) & (RingCapacity - 1U)] = data[i];
    m_write.store(write + accepted, std::memory_order_release);
}

std::size_t PulseAudioBackend::FloatRingBuffer::pop(float *data, std::size_t count) noexcept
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

void PulseAudioBackend::contextStateCallback(pa_context *, void *userdata)
{
    auto *self = static_cast<PulseAudioBackend *>(userdata);
    pa_threaded_mainloop_signal(self->m_loop, 0);
}

void PulseAudioBackend::streamStateCallback(pa_stream *, void *userdata)
{
    auto *self = static_cast<PulseAudioBackend *>(userdata);
    pa_threaded_mainloop_signal(self->m_loop, 0);
}

void PulseAudioBackend::operationStateCallback(pa_operation *, void *userdata)
{
    auto *self = static_cast<PulseAudioBackend *>(userdata);
    pa_threaded_mainloop_signal(self->m_loop, 0);
}

void PulseAudioBackend::serverInfoCallback(pa_context *, const pa_server_info *info, void *userdata)
{
    auto *self = static_cast<PulseAudioBackend *>(userdata);
    if (info && info->default_sink_name) {
        self->m_originalSinkName = info->default_sink_name;
        self->m_originalSinkDescription = info->default_sink_name;
    }
}

void PulseAudioBackend::sinkInfoCallback(pa_context *, const pa_sink_info *info, int, void *userdata)
{
    auto *target = static_cast<std::pair<PulseAudioBackend *, std::uint32_t *> *>(userdata);
    if (info) {
        *target->second = info->index;
        if (target->first->m_originalSinkName == info->name && info->description)
            target->first->m_originalSinkDescription = info->description;
    }
}

void PulseAudioBackend::moduleCallback(pa_context *, std::uint32_t index, void *userdata)
{
    auto *self = static_cast<PulseAudioBackend *>(userdata);
    self->m_moduleIndex = index;
}

void PulseAudioBackend::sinkInputListCallback(pa_context *, const pa_sink_input_info *info,
                                               int eol, void *userdata)
{
    auto *self = static_cast<PulseAudioBackend *>(userdata);
    if (eol != 0 || !info || self->m_virtualSinkIndex == PA_INVALID_INDEX)
        return;

    if (!self->m_collectVirtualOnly) {
        if (info->sink != self->m_virtualSinkIndex) {
            self->m_sinkInputRoutes.emplace_back(info->index, info->sink);
            self->m_selectedSinkInputs.emplace_back(info->index, info->sink);
        }
        return;
    }

    if (info->sink != self->m_virtualSinkIndex)
        return;

    const auto previous = std::find_if(
        self->m_sinkInputRoutes.begin(), self->m_sinkInputRoutes.end(),
        [info](const auto &route) { return route.first == info->index; });
    const std::uint32_t destination = previous != self->m_sinkInputRoutes.end()
        ? previous->second : self->m_originalSinkIndex;
    self->m_selectedSinkInputs.emplace_back(info->index, destination);
}

void PulseAudioBackend::recordReadCallback(pa_stream *stream, std::size_t, void *userdata)
{
    auto *self = static_cast<PulseAudioBackend *>(userdata);
    for (;;) {
        const void *data = nullptr;
        std::size_t bytes = 0;
        if (pa_stream_peek(stream, &data, &bytes) < 0 || bytes == 0)
            break;
        self->processCaptured(data, bytes);
        pa_stream_drop(stream);
    }
}

void PulseAudioBackend::playbackWriteCallback(pa_stream *stream, std::size_t, void *userdata)
{
    auto *self = static_cast<PulseAudioBackend *>(userdata);
    void *buffer = nullptr;
    std::size_t bytes = 0;
    if (pa_stream_begin_write(stream, &buffer, &bytes) < 0 || buffer == nullptr || bytes == 0)
        return;

    auto *samples = static_cast<float *>(buffer);
    const std::size_t sampleCount = bytes / sizeof(float);
    const std::size_t copied = self->m_ring.pop(samples, sampleCount);
    if (copied < sampleCount)
        std::fill(samples + copied, samples + sampleCount, 0.0F);

    if (pa_stream_write(stream, buffer, sampleCount * sizeof(float), nullptr, 0, PA_SEEK_RELATIVE) < 0)
        pa_stream_cancel_write(stream);
}

bool PulseAudioBackend::waitForOperation(pa_operation *operation)
{
    if (!operation)
        return false;

    pa_operation_set_state_callback(
        operation, &PulseAudioBackend::operationStateCallback, this);
    while (pa_operation_get_state(operation) == PA_OPERATION_RUNNING)
        pa_threaded_mainloop_wait(m_loop);

    const bool completed = pa_operation_get_state(operation) == PA_OPERATION_DONE;
    pa_operation_unref(operation);
    return completed;
}

bool PulseAudioBackend::waitForContextReady()
{
    while (pa_context_get_state(m_context) != PA_CONTEXT_READY) {
        const auto state = pa_context_get_state(m_context);
        if (!PA_CONTEXT_IS_GOOD(state))
            return false;
        pa_threaded_mainloop_wait(m_loop);
    }
    return true;
}

bool PulseAudioBackend::waitForStreamReady(pa_stream *stream)
{
    while (pa_stream_get_state(stream) != PA_STREAM_READY) {
        const auto state = pa_stream_get_state(stream);
        if (!PA_STREAM_IS_GOOD(state))
            return false;
        pa_threaded_mainloop_wait(m_loop);
    }
    return true;
}

bool PulseAudioBackend::querySinkIndex(const char *name, std::uint32_t &index)
{
    index = PA_INVALID_INDEX;
    auto target = std::make_pair(this, &index);
    pa_operation *operation = pa_context_get_sink_info_by_name(
        m_context, name, &PulseAudioBackend::sinkInfoCallback, &target);
    if (!operation)
        return false;
    const bool completed = waitForOperation(operation);
    return completed && index != PA_INVALID_INDEX;
}

bool PulseAudioBackend::setDefaultSink(const char *name)
{
    pa_operation *operation = pa_context_set_default_sink(m_context, name, nullptr, nullptr);
    if (!operation)
        return false;
    return waitForOperation(operation);
}

bool PulseAudioBackend::moveSinkInputs(std::uint32_t targetSink, bool onlyFromVirtual)
{
    m_selectedSinkInputs.clear();
    m_collectVirtualOnly = onlyFromVirtual;
    pa_operation *listOperation = pa_context_get_sink_input_info_list(
        m_context, &PulseAudioBackend::sinkInputListCallback, this);
    if (!listOperation) {
        m_collectVirtualOnly = false;
        return false;
    }
    const bool listed = waitForOperation(listOperation);
    m_collectVirtualOnly = false;
    if (!listed)
        return false;

    for (const auto &[id, originalRoute] : m_selectedSinkInputs) {
        const std::uint32_t destination = onlyFromVirtual ? originalRoute : targetSink;
        pa_operation *moveOperation = pa_context_move_sink_input_by_index(
            m_context, id, destination, nullptr, nullptr);
        if (!moveOperation)
            continue;
        waitForOperation(moveOperation);
    }
    return true;
}

void PulseAudioBackend::processCaptured(const void *data, std::size_t bytes) noexcept
{
    const std::size_t totalSamples = bytes / sizeof(float);
    if (data == nullptr) {
        m_processBuffer.fill(0.0F);
        std::size_t remaining = totalSamples;
        while (remaining > 0) {
            const std::size_t count = std::min(remaining, m_processBuffer.size());
            m_ring.push(m_processBuffer.data(), count);
            remaining -= count;
        }
        return;
    }

    const auto *input = static_cast<const float *>(data);
    std::size_t offset = 0;
    while (offset + 1U < totalSamples) {
        const std::size_t count = std::min(totalSamples - offset, m_processBuffer.size()) & ~std::size_t{1};
        std::copy_n(input + offset, count, m_processBuffer.data());
        const std::size_t frames = count / 2U;
        m_processor.process(m_processBuffer.data(), frames);
        m_ring.push(m_processBuffer.data(), frames * 2U);
        offset += frames * 2U;
    }
}

bool PulseAudioBackend::start(QString &errorMessage)
{
    if (m_running)
        return true;

    m_loop = pa_threaded_mainloop_new();
    if (!m_loop) {
        errorMessage = QStringLiteral("Could not create the PulseAudio main loop.");
        return false;
    }
    if (pa_threaded_mainloop_start(m_loop) < 0) {
        errorMessage = QStringLiteral("Could not start the audio main loop.");
        pa_threaded_mainloop_free(m_loop);
        m_loop = nullptr;
        return false;
    }

    pa_threaded_mainloop_lock(m_loop);
    m_context = pa_context_new(pa_threaded_mainloop_get_api(m_loop), "Soundly");
    if (!m_context) {
        errorMessage = QStringLiteral("Could not create the audio context.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }

    pa_context_set_state_callback(m_context, &PulseAudioBackend::contextStateCallback, this);
    if (pa_context_connect(m_context, nullptr, PA_CONTEXT_NOFLAGS, nullptr) < 0 ||
        !waitForContextReady()) {
        errorMessage = QStringLiteral("Cannot connect to PipeWire's PulseAudio service. Check that pipewire-pulse is running.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }

    pa_operation *serverOperation = pa_context_get_server_info(
        m_context, &PulseAudioBackend::serverInfoCallback, this);
    if (!serverOperation) {
        errorMessage = QStringLiteral("Could not read the current audio output.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }
    if (!waitForOperation(serverOperation)) {
        errorMessage = QStringLiteral("The audio server did not return device information.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }

    if (m_originalSinkName.empty() || !querySinkIndex(m_originalSinkName.c_str(), m_originalSinkIndex)) {
        errorMessage = QStringLiteral("No active physical audio output was found.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }

    const char *moduleArgs =
        "sink_name=soundly_virtual rate=48000 channels=2 channel_map=front-left,front-right "
        "sink_properties=device.description=Soundly";
    pa_operation *moduleOperation = pa_context_load_module(
        m_context, "module-null-sink", moduleArgs, &PulseAudioBackend::moduleCallback, this);
    if (!moduleOperation) {
        errorMessage = QStringLiteral("Could not create Soundly's virtual audio device.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }
    const bool moduleLoaded = waitForOperation(moduleOperation) &&
                              m_moduleIndex != PA_INVALID_INDEX;
    if (!moduleLoaded || !querySinkIndex(VirtualSinkName, m_virtualSinkIndex)) {
        errorMessage = QStringLiteral("PipeWire could not create the Soundly virtual sink.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }

    if (!setDefaultSink(VirtualSinkName)) {
        errorMessage = QStringLiteral("Could not set Soundly as the default audio output.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }
    m_defaultChanged = true;
    if (!moveSinkInputs(m_virtualSinkIndex, false)) {
        errorMessage = QStringLiteral("Could not route existing desktop audio into Soundly.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }

    pa_sample_spec sampleSpec{};
    sampleSpec.format = PA_SAMPLE_FLOAT32NE;
    sampleSpec.rate = 48000;
    sampleSpec.channels = 2;

    pa_channel_map channelMap{};
    pa_channel_map_init_stereo(&channelMap);

    m_recordStream = pa_stream_new(m_context, "Soundly Capture", &sampleSpec, &channelMap);
    m_playbackStream = pa_stream_new(m_context, "Soundly Output", &sampleSpec, &channelMap);
    if (!m_recordStream || !m_playbackStream) {
        errorMessage = QStringLiteral("Could not create the audio processing streams.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }

    pa_stream_set_state_callback(m_recordStream, &PulseAudioBackend::streamStateCallback, this);
    pa_stream_set_state_callback(m_playbackStream, &PulseAudioBackend::streamStateCallback, this);
    pa_stream_set_read_callback(m_recordStream, &PulseAudioBackend::recordReadCallback, this);
    pa_stream_set_write_callback(m_playbackStream, &PulseAudioBackend::playbackWriteCallback, this);

    pa_buffer_attr recordAttr{};
    recordAttr.maxlength = static_cast<std::uint32_t>(pa_usec_to_bytes(150000, &sampleSpec));
    recordAttr.fragsize = static_cast<std::uint32_t>(pa_usec_to_bytes(10000, &sampleSpec));
    recordAttr.prebuf = static_cast<std::uint32_t>(-1);
    recordAttr.minreq = static_cast<std::uint32_t>(-1);
    recordAttr.tlength = static_cast<std::uint32_t>(-1);

    pa_buffer_attr playbackAttr{};
    playbackAttr.maxlength = static_cast<std::uint32_t>(pa_usec_to_bytes(150000, &sampleSpec));
    playbackAttr.tlength = static_cast<std::uint32_t>(pa_usec_to_bytes(30000, &sampleSpec));
    playbackAttr.prebuf = static_cast<std::uint32_t>(-1);
    playbackAttr.minreq = static_cast<std::uint32_t>(pa_usec_to_bytes(5000, &sampleSpec));
    playbackAttr.fragsize = static_cast<std::uint32_t>(-1);

    const auto flags = static_cast<pa_stream_flags_t>(PA_STREAM_ADJUST_LATENCY);
    if (pa_stream_connect_record(m_recordStream, "soundly_virtual.monitor", &recordAttr, flags) < 0 ||
        pa_stream_connect_playback(m_playbackStream, m_originalSinkName.c_str(), &playbackAttr,
                                   flags, nullptr, nullptr) < 0 ||
        !waitForStreamReady(m_recordStream) || !waitForStreamReady(m_playbackStream)) {
        errorMessage = QStringLiteral("Could not connect the virtual device to the physical output.");
        pa_threaded_mainloop_unlock(m_loop);
        stop();
        return false;
    }

    m_running = true;
    pa_threaded_mainloop_unlock(m_loop);
    return true;
}

void PulseAudioBackend::stop()
{
    if (!m_loop)
        return;

    pa_threaded_mainloop_lock(m_loop);
    if (m_context && pa_context_get_state(m_context) == PA_CONTEXT_READY) {
        if (m_defaultChanged && m_originalSinkIndex != PA_INVALID_INDEX) {
            setDefaultSink(m_originalSinkName.c_str());
            moveSinkInputs(m_originalSinkIndex, true);
        }

        if (m_recordStream) {
            pa_stream_disconnect(m_recordStream);
            pa_stream_unref(m_recordStream);
            m_recordStream = nullptr;
        }
        if (m_playbackStream) {
            pa_stream_disconnect(m_playbackStream);
            pa_stream_unref(m_playbackStream);
            m_playbackStream = nullptr;
        }
        if (m_moduleIndex != PA_INVALID_INDEX) {
            pa_operation *unloadOperation = pa_context_unload_module(m_context, m_moduleIndex, nullptr, nullptr);
            if (unloadOperation) {
                waitForOperation(unloadOperation);
            }
        }
        pa_context_disconnect(m_context);
    }

    if (m_context) {
        pa_context_unref(m_context);
        m_context = nullptr;
    }
    pa_threaded_mainloop_unlock(m_loop);
    pa_threaded_mainloop_stop(m_loop);
    pa_threaded_mainloop_free(m_loop);
    m_loop = nullptr;

    m_moduleIndex = PA_INVALID_INDEX;
    m_originalSinkIndex = PA_INVALID_INDEX;
    m_virtualSinkIndex = PA_INVALID_INDEX;
    m_defaultChanged = false;
    m_running = false;
    m_collectVirtualOnly = false;
    m_sinkInputRoutes.clear();
    m_selectedSinkInputs.clear();
    m_originalSinkName.clear();
    m_originalSinkDescription.clear();
}

QString PulseAudioBackend::outputDescription() const
{
    return QString::fromStdString(m_originalSinkDescription);
}
