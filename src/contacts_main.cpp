#include "app/AppSettings.h"
#include "app/ContactsController.h"
#include "app/ThemePalette.h"
#include "ipc/DaemonClient.h"

#include <QApplication>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QWindow>

#ifndef PELLIPER_VERSION
#define PELLIPER_VERSION "0.1.8"
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Pelliper"));
    QApplication::setOrganizationDomain(QStringLiteral("pelliper.com"));
    QApplication::setApplicationName(QStringLiteral("pelliper-contacts"));
    QApplication::setApplicationDisplayName(QStringLiteral("Contacts"));
    QApplication::setApplicationVersion(QStringLiteral(PELLIPER_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("com.pelliper.Contacts"));
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("com.pelliper.Contacts"),
                                                 QIcon(QStringLiteral(":/icons/pelliper-contacts.svg"))));

    const QString instanceKey = QStringLiteral("com.pelliper.Contacts.instance");
    QLocalSocket probe;
    probe.connectToServer(instanceKey);
    if (probe.waitForConnected(200)) {
        probe.write("raise\n");
        probe.flush();
        probe.waitForBytesWritten(200);
        probe.disconnectFromServer();
        return 0;
    }
    QLocalServer::removeServer(instanceKey);
    QLocalServer instanceServer;
    instanceServer.listen(instanceKey);

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
#ifdef PELLIPER_USE_KDE
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
#endif
    }

    PelliperTheme::installDarkFallbackPalette(app);

    DaemonClient daemonClient;
    ContactsController contactsController(&daemonClient);
    AppSettings appSettings;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("daemonClient"), &daemonClient);
    engine.rootContext()->setContextProperty(QStringLiteral("contactsController"), &contactsController);
    engine.rootContext()->setContextProperty(QStringLiteral("appSettings"), &appSettings);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("com.pelliper.contacts"), QStringLiteral("ContactsWindow"));
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    QObject::connect(&instanceServer, &QLocalServer::newConnection, &app, [&]() {
        while (QLocalSocket *sock = instanceServer.nextPendingConnection()) {
            QObject::connect(sock, &QLocalSocket::disconnected, sock, &QObject::deleteLater);
            sock->close();
        }
        for (QObject *obj : engine.rootObjects()) {
            if (auto *win = qobject_cast<QWindow *>(obj)) {
                win->show();
                win->raise();
                win->requestActivate();
                break;
            }
        }
    });

    daemonClient.connectToDaemon();
    return app.exec();
}
