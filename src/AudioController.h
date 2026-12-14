#pragma once

#include "audio/DspProcessor.h"
#include "audio/PipeWireBackend.h"

#include <QObject>
#include <QTimer>
#include <QVariantList>

#include <array>

class AudioController final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString outputDevice READ outputDevice NOTIFY statusChanged)
    Q_PROPERTY(quint32 sampleRate READ sampleRate NOTIFY statsChanged)
    Q_PROPERTY(quint32 outputSampleRate READ outputSampleRate NOTIFY statsChanged)
    Q_PROPERTY(qulonglong underrunFrames READ underrunFrames NOTIFY statsChanged)
    Q_PROPERTY(qulonglong overrunFrames READ overrunFrames NOTIFY statsChanged)
    Q_PROPERTY(qulonglong bufferStarvationEvents READ bufferStarvationEvents NOTIFY statsChanged)
    Q_PROPERTY(QVariantList eqBands READ eqBands NOTIFY settingsChanged)
    Q_PROPERTY(double bass READ bass WRITE setBass NOTIFY settingsChanged)
    Q_PROPERTY(double clarity READ clarity WRITE setClarity NOTIFY settingsChanged)
    Q_PROPERTY(double ambience READ ambience WRITE setAmbience NOTIFY settingsChanged)
    Q_PROPERTY(double width READ width WRITE setWidth NOTIFY settingsChanged)
    Q_PROPERTY(double masterGain READ masterGain WRITE setMasterGain NOTIFY settingsChanged)
    Q_PROPERTY(double leveling READ leveling WRITE setLeveling NOTIFY settingsChanged)
    Q_PROPERTY(double dynamicBoost READ dynamicBoost WRITE setDynamicBoost NOTIFY settingsChanged)
    Q_PROPERTY(QString preset READ preset NOTIFY settingsChanged)

public:
    explicit AudioController(QObject *parent = nullptr);
    ~AudioController() override;

    bool active() const noexcept { return m_backend.isRunning(); }
    QString status() const { return m_status; }
    QString outputDevice() const;
    quint32 sampleRate() const noexcept;
    quint32 outputSampleRate() const noexcept;
    qulonglong underrunFrames() const noexcept;
    qulonglong overrunFrames() const noexcept;
    qulonglong bufferStarvationEvents() const noexcept;
    QVariantList eqBands() const;
    double bass() const noexcept { return m_bass; }
    double clarity() const noexcept { return m_clarity; }
    double ambience() const noexcept { return m_ambience; }
    double width() const noexcept { return m_width; }
    double masterGain() const noexcept { return m_masterGain; }
    double leveling() const noexcept { return m_leveling; }
    double dynamicBoost() const noexcept { return m_dynamicBoost; }
    QString preset() const { return m_preset; }

    Q_INVOKABLE void toggle();
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void setEqBand(int index, double gainDb);
    Q_INVOKABLE void applyPreset(const QString &name);

    void setBass(double value);
    void setClarity(double value);
    void setAmbience(double value);
    void setWidth(double value);
    void setMasterGain(double value);
    void setLeveling(double value);
    void setDynamicBoost(double value);

signals:
    void activeChanged();
    void statusChanged();
    void settingsChanged();
    void statsChanged();

private:
    void syncDsp();
    void saveSettings() const;
    void setStatus(const QString &status);
    void refreshStats();

    DspProcessor m_processor;
    PipeWireBackend m_backend;
    QTimer m_statsTimer;
    std::array<double, DspProcessor::EqBandCount> m_eq{};
    double m_bass{2.0};
    double m_clarity{2.0};
    double m_ambience{1.0};
    double m_width{2.0};
    double m_masterGain{-2.0};
    double m_leveling{1.5};
    double m_dynamicBoost{1.0};
    QString m_preset{QStringLiteral("Balanced")};
    QString m_status{QStringLiteral("Ready · Native PipeWire backend")};
};
