#include "AudioController.h"

#include <QSettings>
#include <algorithm>

AudioController::AudioController(QObject *parent)
    : QObject(parent)
    , m_backend(m_processor)
{
    QSettings settings;
    const bool hasSavedPreset = settings.contains(QStringLiteral("audio/preset"));
    m_preset = settings.value(QStringLiteral("audio/preset"), m_preset).toString();
    m_bass = settings.value(QStringLiteral("audio/bass"), m_bass).toDouble();
    m_clarity = settings.value(QStringLiteral("audio/clarity"), m_clarity).toDouble();
    m_ambience = settings.value(QStringLiteral("audio/ambience"), m_ambience).toDouble();
    m_width = settings.value(QStringLiteral("audio/width"), m_width).toDouble();
    m_masterGain = settings.value(QStringLiteral("audio/masterGain"), m_masterGain).toDouble();
    m_leveling = settings.value(QStringLiteral("audio/leveling"), m_leveling).toDouble();
    m_dynamicBoost = settings.value(QStringLiteral("audio/dynamicBoost"), m_dynamicBoost).toDouble();
    for (std::size_t i = 0; i < m_eq.size(); ++i) {
        const QString key = QStringLiteral("audio/eq/%1").arg(i);
        m_eq[i] = settings.value(key, 0.0).toDouble();
    }

    // First launch and the old Balanced profile now start from the new General sound.
    // Legacy names are migrated once so the preset selector always matches the engine.
    if (!hasSavedPreset || m_preset == QStringLiteral("Balanced")) {
        applyPreset(QStringLiteral("General"));
    } else if (m_preset == QStringLiteral("Cinema")) {
        applyPreset(QStringLiteral("Movies"));
    } else if (m_preset == QStringLiteral("Bass")) {
        applyPreset(QStringLiteral("Bass Boost"));
    } else {
        syncDsp();
    }

    m_statsTimer.setInterval(500);
    connect(&m_statsTimer, &QTimer::timeout, this, &AudioController::refreshStats);
}

AudioController::~AudioController()
{
    stop();
}

QString AudioController::outputDevice() const
{
    const QString device = m_backend.outputDescription();
    return device.isEmpty() ? QStringLiteral("System default output") : device;
}

quint32 AudioController::sampleRate() const noexcept
{
    return static_cast<quint32>(m_backend.sampleRate());
}

quint32 AudioController::outputSampleRate() const noexcept
{
    return static_cast<quint32>(m_backend.outputSampleRate());
}

qulonglong AudioController::underrunFrames() const noexcept
{
    return static_cast<qulonglong>(m_backend.underrunFrames());
}

qulonglong AudioController::overrunFrames() const noexcept
{
    return static_cast<qulonglong>(m_backend.overrunFrames());
}

qulonglong AudioController::bufferStarvationEvents() const noexcept
{
    return static_cast<qulonglong>(m_backend.bufferStarvationEvents());
}

QVariantList AudioController::eqBands() const
{
    QVariantList result;
    result.reserve(static_cast<qsizetype>(m_eq.size()));
    for (const double gain : m_eq)
        result.append(gain);
    return result;
}

void AudioController::setStatus(const QString &value)
{
    if (m_status == value)
        return;
    m_status = value;
    emit statusChanged();
}

void AudioController::saveSettings() const
{
    QSettings settings;
    settings.setValue(QStringLiteral("audio/preset"), m_preset);
    settings.setValue(QStringLiteral("audio/bass"), m_bass);
    settings.setValue(QStringLiteral("audio/clarity"), m_clarity);
    settings.setValue(QStringLiteral("audio/ambience"), m_ambience);
    settings.setValue(QStringLiteral("audio/width"), m_width);
    settings.setValue(QStringLiteral("audio/masterGain"), m_masterGain);
    settings.setValue(QStringLiteral("audio/leveling"), m_leveling);
    settings.setValue(QStringLiteral("audio/dynamicBoost"), m_dynamicBoost);
    for (std::size_t i = 0; i < m_eq.size(); ++i)
        settings.setValue(QStringLiteral("audio/eq/%1").arg(i), m_eq[i]);
}

void AudioController::syncDsp()
{
    for (std::size_t i = 0; i < m_eq.size(); ++i)
        m_processor.setEqBand(i, static_cast<float>(m_eq[i]));
    m_processor.setBass(static_cast<float>(m_bass));
    m_processor.setClarity(static_cast<float>(m_clarity));
    m_processor.setAmbience(static_cast<float>(m_ambience));
    m_processor.setWidth(static_cast<float>(m_width));
    m_processor.setMasterGain(static_cast<float>(m_masterGain));
    m_processor.setLeveling(static_cast<float>(m_leveling));
    m_processor.setDynamicBoost(static_cast<float>(m_dynamicBoost));
    saveSettings();
    emit settingsChanged();
}

void AudioController::toggle()
{
    if (active())
        stop();
    else
        start();
}

void AudioController::start()
{
    if (active())
        return;

    QString error;
    if (!m_backend.start(error)) {
        setStatus(error);
        emit activeChanged();
        emit statsChanged();
        return;
    }

    setStatus(QStringLiteral("Processing system audio · %1 · %2 Hz")
                  .arg(outputDevice())
                  .arg(sampleRate()));
    m_statsTimer.start();
    emit activeChanged();
    emit statsChanged();
}

void AudioController::stop()
{
    if (!active())
        return;

    m_statsTimer.stop();
    m_backend.stop();
    setStatus(QStringLiteral("Audio processing is off · Original output restored"));
    emit activeChanged();
    emit statsChanged();
}

void AudioController::refreshStats()
{
    emit statsChanged();
}

void AudioController::setEqBand(int index, double gainDb)
{
    if (index < 0 || index >= static_cast<int>(m_eq.size()))
        return;
    m_eq[static_cast<std::size_t>(index)] = std::clamp(gainDb, -12.0, 12.0);
    m_processor.setEqBand(static_cast<std::size_t>(index), static_cast<float>(gainDb));
    m_preset = QStringLiteral("Custom");
    saveSettings();
    emit settingsChanged();
}

void AudioController::setBass(double value)
{
    m_bass = std::clamp(value, 0.0, 10.0);
    m_processor.setBass(static_cast<float>(m_bass));
    m_preset = QStringLiteral("Custom");
    saveSettings();
    emit settingsChanged();
}

void AudioController::setClarity(double value)
{
    m_clarity = std::clamp(value, 0.0, 10.0);
    m_processor.setClarity(static_cast<float>(m_clarity));
    m_preset = QStringLiteral("Custom");
    saveSettings();
    emit settingsChanged();
}

void AudioController::setAmbience(double value)
{
    m_ambience = std::clamp(value, 0.0, 10.0);
    m_processor.setAmbience(static_cast<float>(m_ambience));
    m_preset = QStringLiteral("Custom");
    saveSettings();
    emit settingsChanged();
}

void AudioController::setWidth(double value)
{
    m_width = std::clamp(value, 0.0, 10.0);
    m_processor.setWidth(static_cast<float>(m_width));
    m_preset = QStringLiteral("Custom");
    saveSettings();
    emit settingsChanged();
}

void AudioController::setMasterGain(double value)
{
    m_masterGain = std::clamp(value, -18.0, 6.0);
    m_processor.setMasterGain(static_cast<float>(m_masterGain));
    m_preset = QStringLiteral("Custom");
    saveSettings();
    emit settingsChanged();
}

void AudioController::setLeveling(double value)
{
    m_leveling = std::clamp(value, 0.0, 10.0);
    m_processor.setLeveling(static_cast<float>(m_leveling));
    m_preset = QStringLiteral("Custom");
    saveSettings();
    emit settingsChanged();
}

void AudioController::setDynamicBoost(double value)
{
    m_dynamicBoost = std::clamp(value, 0.0, 10.0);
    m_processor.setDynamicBoost(static_cast<float>(m_dynamicBoost));
    m_preset = QStringLiteral("Custom");
    saveSettings();
    emit settingsChanged();
}

void AudioController::applyPreset(const QString &name)
{
    QString presetName = name.trimmed();
    if (presetName == QStringLiteral("Balanced"))
        presetName = QStringLiteral("General");
    else if (presetName == QStringLiteral("Cinema"))
        presetName = QStringLiteral("Movies");
    else if (presetName == QStringLiteral("Bass"))
        presetName = QStringLiteral("Bass Boost");

    m_preset = presetName;
    m_eq.fill(0.0);

    if (presetName == QStringLiteral("General")) {
        // The everyday profile: fuller low end, clean presence and a restrained stereo lift.
        m_eq = {-0.8, 0.2, 0.9, 0.5, 0.0, 0.6, 1.0, 1.0, 0.6, 0.2};
        m_bass = 4.5; m_clarity = 4.2; m_ambience = 1.4; m_width = 3.8; m_masterGain = -2.2;
        m_leveling = 2.8; m_dynamicBoost = 2.6;
    } else if (presetName == QStringLiteral("Enhanced")) {
        m_eq = {-1.0, 0.5, 1.0, 0.5, 0.0, 1.0, 1.5, 1.5, 1.0, 0.5};
        m_bass = 4.8; m_clarity = 5.2; m_ambience = 2.2; m_width = 4.8; m_masterGain = -2.8;
        m_leveling = 3.2; m_dynamicBoost = 3.4;
    } else if (presetName == QStringLiteral("Music")) {
        m_eq = {-1.5, 0.0, 1.5, 1.0, -0.5, 1.5, 2.2, 2.2, 1.5, 0.5};
        m_bass = 6.0; m_clarity = 6.5; m_ambience = 2.5; m_width = 5.5; m_masterGain = -3.2;
        m_leveling = 3.5; m_dynamicBoost = 4.0;
    } else if (presetName == QStringLiteral("Movies")) {
        m_eq = {1.5, 2.0, 1.4, 0.5, -0.2, 0.5, 1.2, 1.8, 1.5, 1.0};
        m_bass = 6.2; m_clarity = 4.8; m_ambience = 5.0; m_width = 7.0; m_masterGain = -4.0;
        m_leveling = 3.2; m_dynamicBoost = 3.2;
    } else if (presetName == QStringLiteral("Gaming")) {
        m_eq = {-1.0, -1.0, -0.5, 0.5, 2.0, 3.0, 3.5, 3.0, 2.0, 1.0};
        m_bass = 1.8; m_clarity = 6.2; m_ambience = 0.2; m_width = 5.2; m_masterGain = -3.0;
        m_leveling = 1.8; m_dynamicBoost = 2.8;
    } else if (presetName == QStringLiteral("Bass Boost")) {
        m_eq = {3.0, 3.0, 2.0, 1.0, -0.5, -1.0, -0.5, 0.0, 0.0, 0.0};
        m_bass = 8.8; m_clarity = 3.4; m_ambience = 0.4; m_width = 2.8; m_masterGain = -5.0;
        m_leveling = 3.2; m_dynamicBoost = 3.5;
    } else if (presetName == QStringLiteral("Deep Bass")) {
        m_eq = {4.0, 3.0, 2.0, 0.5, -1.0, -1.5, -1.0, -0.5, -0.5, -0.5};
        m_bass = 10.0; m_clarity = 2.8; m_ambience = 0.2; m_width = 2.5; m_masterGain = -6.5;
        m_leveling = 3.5; m_dynamicBoost = 3.8;
    } else if (presetName == QStringLiteral("Podcast")) {
        m_eq = {-1.0, -0.5, 0.5, 2.0, 3.5, 3.0, 1.5, 0.5, 0.0, -0.5};
        m_bass = 1.5; m_clarity = 5.0; m_ambience = 0.2; m_width = 1.2; m_masterGain = -2.5;
        m_leveling = 5.0; m_dynamicBoost = 3.2;
    } else if (presetName == QStringLiteral("Vocal Boost")) {
        m_eq = {-2.0, -1.0, 0.0, 2.0, 4.0, 3.5, 1.5, 0.5, -0.5, -1.0};
        m_bass = 1.2; m_clarity = 5.5; m_ambience = 0.5; m_width = 1.8; m_masterGain = -3.0;
        m_leveling = 4.2; m_dynamicBoost = 3.0;
    } else if (presetName == QStringLiteral("Treble Boost")) {
        m_eq = {-2.5, -1.5, -0.5, 0.0, 0.5, 1.5, 2.5, 3.5, 4.0, 3.0};
        m_bass = 2.0; m_clarity = 8.0; m_ambience = 1.0; m_width = 3.5; m_masterGain = -4.5;
        m_leveling = 3.0; m_dynamicBoost = 2.4;
    } else if (presetName == QStringLiteral("Night Mode")) {
        m_eq = {2.0, 1.5, 1.0, 0.0, -2.0, -2.0, -1.0, 0.0, 0.5, 0.5};
        m_bass = 2.5; m_clarity = 2.8; m_ambience = 1.0; m_width = 2.2; m_masterGain = -2.0;
        m_leveling = 6.0; m_dynamicBoost = 4.5;
    } else if (presetName == QStringLiteral("Spatial")) {
        m_eq = {-1.0, -0.5, 0.0, 0.5, 0.5, 1.2, 1.8, 2.0, 1.5, 1.0};
        m_bass = 2.5; m_clarity = 4.5; m_ambience = 6.5; m_width = 8.0; m_masterGain = -4.0;
        m_leveling = 2.5; m_dynamicBoost = 2.5;
    } else if (presetName == QStringLiteral("Flat")) {
        m_eq.fill(0.0);
        m_bass = 0.0; m_clarity = 0.0; m_ambience = 0.0; m_width = 0.0; m_masterGain = 0.0;
        m_leveling = 0.0; m_dynamicBoost = 0.0;
    } else {
        // Unknown names never leave the UI and engine in a mismatched state.
        m_preset = QStringLiteral("General");
        m_eq = {-0.8, 0.2, 0.9, 0.5, 0.0, 0.6, 1.0, 1.0, 0.6, 0.2};
        m_bass = 4.5; m_clarity = 4.2; m_ambience = 1.4; m_width = 3.8; m_masterGain = -2.2;
        m_leveling = 2.8; m_dynamicBoost = 2.6;
    }

    syncDsp();
}