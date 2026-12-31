#include <QApplication>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QWindow>

#include "app/AppSettings.h"
#include "app/CalendarController.h"
#include "ipc/DaemonClient.h"

#ifndef PELLIPER_VERSION
#define PELLIPER_VERSION "0.1.7"
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("Pelliper"));
    QCoreApplication::setApplicationName(QStringLiteral("pelliper-calendar"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Calendar"));
    QCoreApplication::setApplicationVersion(QStringLiteral(PELLIPER_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("com.pelliper.Calendar"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("x-office-calendar"),
                                       QIcon(QStringLiteral(":/icons/pelliper-calendar.svg"))));

    const QString singleInstanceKey = QStringLiteral("com.pelliper.Calendar.instance");
    {
        QLocalSocket probe;
        probe.connectToServer(singleInstanceKey);
        if (probe.waitForConnected(200)) {
            probe.write("activate\n");
            probe.waitForBytesWritten(200);
            return 0;
        }
    }
    QLocalServer::removeServer(singleInstanceKey);
    QLocalServer instanceServer;
    instanceServer.listen(singleInstanceKey);

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
#ifdef PELLIPER_USE_KDE
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
#endif
    }

    AppSettings appSettings;
    DaemonClient daemonClient;
    CalendarController calendarController(&daemonClient);
    daemonClient.connectToDaemon();

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("appSettings"), &appSettings);
    engine.rootContext()->setContextProperty(QStringLiteral("daemonClient"), &daemonClient);
    engine.rootContext()->setContextProperty(QStringLiteral("calendarController"), &calendarController);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("com.pelliper.calendar"), QStringLiteral("CalendarWindow"));

    QObject::connect(&instanceServer, &QLocalServer::newConnection, &app, [&instanceServer, &engine]() {
        while (auto *sock = instanceServer.nextPendingConnection()) {
            sock->deleteLater();
        }
        const auto objs = engine.rootObjects();
        if (!objs.isEmpty()) {
            if (auto *win = qobject_cast<QWindow *>(objs.first())) {
                win->show();
                win->raise();
                win->requestActivate();
            }
        }
    });

    return app.exec();
}
