#include "AudioController.h"

#include <QAction>
#include <QApplication>
#include <QIcon>
#include <QMenu>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSystemTrayIcon>

namespace
{
class SystemTrayController final
{
public:
    SystemTrayController(QApplication &app, AudioController &audio,
                         QQuickWindow *window, const QIcon &icon, bool available)
        : m_app(app)
        , m_audio(audio)
        , m_window(window)
        , m_icon(icon)
    {
        m_icon.setToolTip(QStringLiteral("Soundly"));
        m_icon.setContextMenu(&m_menu);

        QAction *openAction = m_menu.addAction(QStringLiteral("Open Soundly"));
        m_toggleAction = m_menu.addAction(QStringLiteral("Enable processing"));
        m_toggleAction->setCheckable(true);
        m_menu.addSeparator();
        QAction *quitAction = m_menu.addAction(QStringLiteral("Quit Soundly"));

        QObject::connect(openAction, &QAction::triggered, &m_app, [this] {
            showWindow();
        });
        QObject::connect(m_toggleAction, &QAction::triggered, &m_app, [this] {
            m_audio.toggle();
            updateState();
        });
        QObject::connect(quitAction, &QAction::triggered, &m_app, [this] {
            m_audio.stop();
            m_app.quit();
        });
        QObject::connect(&m_audio, &AudioController::activeChanged, &m_app, [this] {
            updateState();
        });
        QObject::connect(&m_icon, &QSystemTrayIcon::activated, &m_app,
                         [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger ||
                reason == QSystemTrayIcon::DoubleClick) {
                showWindow();
            }
        });

        m_icon.setVisible(available);
        updateState();
    }

private:
    void showWindow()
    {
        if (m_window == nullptr)
            return;

        m_window->showNormal();
        m_window->raise();
        m_window->requestActivate();
    }

    void updateState()
    {
        const bool active = m_audio.active();
        m_toggleAction->setText(active
            ? QStringLiteral("Disable processing")
            : QStringLiteral("Enable processing"));
        m_toggleAction->setChecked(active);
        m_icon.setToolTip(active
            ? QStringLiteral("Soundly · Processing active")
            : QStringLiteral("Soundly · Processing off"));
    }

    QApplication &m_app;
    AudioController &m_audio;
    QQuickWindow *m_window{nullptr};
    QMenu m_menu;
    QSystemTrayIcon m_icon;
    QAction *m_toggleAction{nullptr};
};
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Soundly"));
    QApplication::setOrganizationName(QStringLiteral("B1O"));
    QApplication::setApplicationVersion(QStringLiteral("0.2.0"));
    // Match the installed soundly.desktop ID so Wayland/Hyprland can identify the app.
    QApplication::setDesktopFileName(QStringLiteral("soundly"));

    const QIcon appIcon(QStringLiteral(":/qt/qml/Soundly/data/soundly.svg"));
    QApplication::setWindowIcon(appIcon);

    const bool trayAvailable = QSystemTrayIcon::isSystemTrayAvailable();
    app.setQuitOnLastWindowClosed(!trayAvailable);

    AudioController controller;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("soundly"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("systemTrayAvailable"), trayAvailable);
    engine.loadFromModule(QStringLiteral("Soundly"), QStringLiteral("Main"));

    if (engine.rootObjects().isEmpty())
        return 1;

    // CI instantiates the real QML scene offscreen without starting the tray.
    if (app.arguments().contains(QStringLiteral("--smoke-test")))
        return 0;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (window == nullptr)
        return 1;

    SystemTrayController tray(app, controller, window, appIcon, trayAvailable);

    // Start minimized to the tray when a StatusNotifier host is available.
    if (trayAvailable && app.arguments().contains(QStringLiteral("--background")))
        window->hide();

    return app.exec();
}
