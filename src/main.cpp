#include "AudioController.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QIcon>
#include <QUrl>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Soundly"));
    QGuiApplication::setOrganizationName(QStringLiteral("B1O"));
    QGuiApplication::setApplicationVersion(QStringLiteral("0.2.0"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Soundly/data/soundly.svg")));

    AudioController controller;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("soundly"), &controller);
    engine.loadFromModule(QStringLiteral("Soundly"), QStringLiteral("Main"));

    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
