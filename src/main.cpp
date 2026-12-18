#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include "tracker.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("r-mme"));
    app.setOrganizationName(QStringLiteral("dudpatil07"));
    app.setApplicationVersion(QStringLiteral("0.1"));
    app.setDesktopFileName(QStringLiteral("r-mme"));

    KLocalizedString::setApplicationDomain("r-mme");

    Tracker tracker;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("tracker"), &tracker);
    KLocalization::setupLocalizedContext(&engine);
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("RMme"), QStringLiteral("Main"));

    return app.exec();
}
