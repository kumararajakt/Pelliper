#include <QApplication>
#include <QIcon>
#include <QMenu>
#include <QPainter>
#include <QPixmapCache>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QWindow>

#ifdef __GLIBC__
#include <malloc.h>
#endif

#ifdef PELLIPER_USE_KDE
#include <KDBusService>
#include <KLocalizedQmlContext>
#include <KLocalizedString>
#else
#include <QLocalServer>
#include <QLocalSocket>
#endif

#include "app/AccountController.h"
#include "app/AppSettings.h"
#include "app/AvatarImageProvider.h"
#include "app/CalendarController.h"
#include "app/MessageController.h"
#include "app/NotificationService.h"
#include "app/ThemePalette.h"
#include "ipc/DaemonClient.h"
#include "models/FolderModel.h"
#include "models/ThreadListModel.h"

#ifdef HAVE_WEBENGINE
#include <QtWebEngineQuick/QtWebEngineQuick>
#include <QWebEngineProfile>
#include <QWebEngineUrlScheme>
#include "web/CidSchemeHandler.h"
#endif

#ifndef PELLIPER_VERSION
#define PELLIPER_VERSION "0.2.1"
#endif

int main(int argc, char *argv[])
{
#ifdef HAVE_WEBENGINE
    QWebEngineUrlScheme cidScheme("pelliper-cid");
    cidScheme.setSyntax(QWebEngineUrlScheme::Syntax::Path);
    cidScheme.setFlags(QWebEngineUrlScheme::SecureScheme);
    QWebEngineUrlScheme::registerScheme(cidScheme);
    QtWebEngineQuick::initialize();
#endif
    QApplication app(argc, argv);

#ifdef PELLIPER_USE_KDE
    KLocalizedString::setApplicationDomain("pelliper");
#endif

    QCoreApplication::setOrganizationName(QStringLiteral("Pelliper"));
    QCoreApplication::setApplicationName(QStringLiteral("pelliper"));
    QCoreApplication::setApplicationVersion(QStringLiteral(PELLIPER_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("com.pelliper.Pelliper"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("com.pelliper.Pelliper"),
                                       QIcon(QStringLiteral(":/icons/pelliper.svg"))));

    QString startupMailto;
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg.startsWith(QStringLiteral("mailto:"), Qt::CaseInsensitive)) {
            startupMailto = arg;
            break;
        }
    }

#ifdef PELLIPER_USE_KDE
    KDBusService dbusService(KDBusService::Unique);
#else
    const QString singleInstanceKey = QStringLiteral("com.pelliper.Pelliper.instance");
    {
        QLocalSocket probe;
        probe.connectToServer(singleInstanceKey);
        if (probe.waitForConnected(200)) {
            const QByteArray msg = startupMailto.isEmpty()
                ? QByteArrayLiteral("activate\n")
                : (startupMailto.toUtf8() + '\n');
            probe.write(msg);
            probe.waitForBytesWritten(200);
            return 0;
        }
    }
    QLocalServer::removeServer(singleInstanceKey);
    QLocalServer instanceServer;
    instanceServer.listen(singleInstanceKey);
#endif

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
#ifdef PELLIPER_USE_KDE
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
#endif
    }

    PelliperTheme::installDarkFallbackPalette(app);

    AppSettings appSettings;
    const QFont baseAppFont = app.font();
    const double basePointSize = baseAppFont.pointSizeF() > 0 ? baseAppFont.pointSizeF() : 10.0;
    auto applyTextScale = [&app, baseAppFont, basePointSize, &appSettings]() {
        QFont scaled = baseAppFont;
        scaled.setPointSizeF(basePointSize * appSettings.textScale());
        app.setFont(scaled);
    };
    applyTextScale();
    QObject::connect(&appSettings, &AppSettings::textScaleChanged, &app, applyTextScale);

    DaemonClient daemonClient;
    AccountController accountController(&daemonClient);
    CalendarController calendarController(&daemonClient);
    MessageController messageController(&daemonClient);
    messageController.setClockFormat(appSettings.clockFormat());
    NotificationService notificationService(&daemonClient, &appSettings);
    FolderModel folderModel(&daemonClient);
    folderModel.setFolderMode(appSettings.folderMode());
    ThreadListModel threadListModel(&daemonClient);
    threadListModel.setClockFormat(appSettings.clockFormat());

    QObject::connect(&appSettings, &AppSettings::folderModeChanged, &folderModel, [&appSettings, &folderModel]() {
        folderModel.setFolderMode(appSettings.folderMode());
    });
    QObject::connect(&appSettings, &AppSettings::clockFormatChanged, &app, [&appSettings, &threadListModel, &messageController]() {
        const QString fmt = appSettings.clockFormat();
        threadListModel.setClockFormat(fmt);
        messageController.setClockFormat(fmt);
    });

    daemonClient.connectToDaemon();

    QQmlApplicationEngine engine;
    auto *avatarProvider = new AvatarImageProvider(&appSettings);
    engine.addImageProvider(QStringLiteral("avatar"), avatarProvider);
#ifdef PELLIPER_USE_KDE
    engine.rootContext()->setContextObject(new KLocalizedQmlContext(&engine));
#endif
    engine.rootContext()->setContextProperty(QStringLiteral("appSettings"), &appSettings);
    engine.rootContext()->setContextProperty(QStringLiteral("daemonClient"), &daemonClient);
    engine.rootContext()->setContextProperty(QStringLiteral("accountController"), &accountController);
    engine.rootContext()->setContextProperty(QStringLiteral("calendarController"), &calendarController);
    engine.rootContext()->setContextProperty(QStringLiteral("messageController"), &messageController);
    engine.rootContext()->setContextProperty(QStringLiteral("folderModel"), &folderModel);
    engine.rootContext()->setContextProperty(QStringLiteral("threadListModel"), &threadListModel);

#ifdef HAVE_WEBENGINE
    QWebEngineProfile *defaultWebProfile = QWebEngineProfile::defaultProfile();
    defaultWebProfile->setHttpCacheMaximumSize(8 * 1024 * 1024);
    defaultWebProfile->installUrlSchemeHandler(
        QByteArrayLiteral("pelliper-cid"),
        new CidSchemeHandler(&app));
    engine.rootContext()->setContextProperty(QStringLiteral("hasWebEngine"), true);
#else
    engine.rootContext()->setContextProperty(QStringLiteral("hasWebEngine"), false);
#endif

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("com.pelliper.app"), QStringLiteral("Main"));

    auto handleMailtoUrl = [&engine](const QString &raw) {
        if (!raw.startsWith(QStringLiteral("mailto:"), Qt::CaseInsensitive)) {
            return;
        }
        const QUrl url(raw);
        const QUrlQuery q(url);
        const QString to = url.path();
        const QString subject = q.queryItemValue(QStringLiteral("subject"));
        const QString body = q.queryItemValue(QStringLiteral("body"));
        const auto objs = engine.rootObjects();
        if (!objs.isEmpty()) {
            QMetaObject::invokeMethod(objs.first(), "openMailto",
                                      Q_ARG(QVariant, to),
                                      Q_ARG(QVariant, subject),
                                      Q_ARG(QVariant, body));
        }
    };

    if (appSettings.startMinimized()) {
        const auto objs = engine.rootObjects();
        if (!objs.isEmpty()) {
            if (auto *win = qobject_cast<QWindow *>(objs.first())) {
                win->hide();
            }
        }
    }

    auto hasVisibleActiveWindow = []() {
        for (QWindow *w : QGuiApplication::topLevelWindows()) {
            if (w && w->isVisible() && w->visibility() != QWindow::Minimized) {
                return true;
            }
        }
        return false;
    };

    auto *memoryTrimTimer = new QTimer(&app);
    memoryTrimTimer->setSingleShot(true);
    memoryTrimTimer->setInterval(500);

    auto *heapTrimTimer = new QTimer(&app);
    heapTrimTimer->setSingleShot(true);
    heapTrimTimer->setInterval(1500);

    QObject::connect(heapTrimTimer, &QTimer::timeout, &app, [hasVisibleActiveWindow]() {
        if (hasVisibleActiveWindow()) {
            return;
        }
#ifdef __GLIBC__
        malloc_trim(0);
#endif
    });

    QObject::connect(memoryTrimTimer, &QTimer::timeout, &app, [&engine, avatarProvider, hasVisibleActiveWindow, heapTrimTimer]() {
        if (hasVisibleActiveWindow()) {
            return;
        }
        for (QWindow *w : QGuiApplication::topLevelWindows()) {
            if (auto *qw = qobject_cast<QQuickWindow *>(w)) {
                if (!qw->isVisible() || qw->visibility() == QWindow::Minimized) {
                    qw->releaseResources();
                }
            }
        }
        avatarProvider->clearMemoryCache();
        QPixmapCache::clear();
#ifdef HAVE_WEBENGINE
        QWebEngineProfile::defaultProfile()->clearHttpCache();
        QWebEngineProfile::defaultProfile()->clearAllVisitedLinks();
#endif
        engine.collectGarbage();
        engine.trimComponentCache();
#ifdef __GLIBC__
        malloc_trim(0);
#endif
        heapTrimTimer->start();
    });

    if (!engine.rootObjects().isEmpty()) {
        if (auto *mainWin = qobject_cast<QWindow *>(engine.rootObjects().first())) {
            auto scheduleOrCancelTrim = [mainWin, memoryTrimTimer, heapTrimTimer]() {
                if (!mainWin->isVisible() || mainWin->visibility() == QWindow::Minimized) {
                    memoryTrimTimer->start();
                } else {
                    memoryTrimTimer->stop();
                    heapTrimTimer->stop();
                }
            };
            QObject::connect(mainWin, &QWindow::visibleChanged, &app, [scheduleOrCancelTrim](bool) {
                scheduleOrCancelTrim();
            });
            QObject::connect(mainWin, &QWindow::visibilityChanged, &app, [scheduleOrCancelTrim](QWindow::Visibility) {
                scheduleOrCancelTrim();
            });
            if (!mainWin->isVisible() || mainWin->visibility() == QWindow::Minimized) {
                memoryTrimTimer->start();
            }
        }
    }
    if (!startupMailto.isEmpty()) {
        QMetaObject::invokeMethod(&app, [handleMailtoUrl, startupMailto]() {
            handleMailtoUrl(startupMailto);
        }, Qt::QueuedConnection);
    }

    auto showMainWindow = [&engine]() {
        const auto objs = engine.rootObjects();
        if (!objs.isEmpty()) {
            if (auto *win = qobject_cast<QWindow *>(objs.first())) {
                win->show();
                win->raise();
                win->requestActivate();
            }
        }
    };

    QObject::connect(&notificationService, &NotificationService::openWindowRequested, &app, showMainWindow);
#ifdef PELLIPER_USE_KDE
    QObject::connect(&dbusService, &KDBusService::activateRequested, &app, [showMainWindow, handleMailtoUrl](const QStringList &arguments, const QString &) {
        showMainWindow();
        for (int i = 1; i < arguments.size(); ++i) {
            if (arguments.at(i).startsWith(QStringLiteral("mailto:"), Qt::CaseInsensitive)) {
                handleMailtoUrl(arguments.at(i));
                break;
            }
        }
    });
#else
    QObject::connect(&instanceServer, &QLocalServer::newConnection, &app, [&instanceServer, showMainWindow, handleMailtoUrl]() {
        while (auto *sock = instanceServer.nextPendingConnection()) {
            QObject::connect(sock, &QLocalSocket::readyRead, sock, [sock, showMainWindow, handleMailtoUrl]() {
                const QString line = QString::fromUtf8(sock->readAll()).trimmed();
                showMainWindow();
                if (line.startsWith(QStringLiteral("mailto:"), Qt::CaseInsensitive)) {
                    handleMailtoUrl(line);
                }
            });
            QObject::connect(sock, &QLocalSocket::disconnected, sock, &QObject::deleteLater);
        }
        showMainWindow();
    });
#endif

    // Always-enabled System Tray Icon
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        app.setQuitOnLastWindowClosed(false);
        const QIcon trayIcon = QIcon::fromTheme(QStringLiteral("com.pelliper.Pelliper"),
                                                QIcon(QStringLiteral(":/icons/pelliper.svg")));
        auto *tray = new QSystemTrayIcon(trayIcon, &app);
        tray->setToolTip(QStringLiteral("Pelliper"));

        auto *trayMenu = new QMenu();
        auto *openAction = trayMenu->addAction(QStringLiteral("Open Pelliper"));
        auto *composeAction = trayMenu->addAction(QStringLiteral("New Message…"));
        trayMenu->addSeparator();
        auto *quitAction = trayMenu->addAction(QStringLiteral("Quit"));

        QObject::connect(openAction, &QAction::triggered, &app, showMainWindow);
        QObject::connect(composeAction, &QAction::triggered, &app, [&engine, showMainWindow]() {
            showMainWindow();
            const auto objs = engine.rootObjects();
            if (!objs.isEmpty()) {
                QMetaObject::invokeMethod(objs.first(), "openComposer");
            }
        });
        QObject::connect(quitAction, &QAction::triggered, &app, &QCoreApplication::quit);
        QObject::connect(tray, &QSystemTrayIcon::activated, &app, [openAction](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger) {
                openAction->trigger();
            }
        });

        tray->setContextMenu(trayMenu);
        tray->show();

        auto updateTrayBadge = [tray, trayIcon, &folderModel, &appSettings]() {
            int totalUnread = 0;
            for (int i = 0; i < folderModel.rowCount(); ++i) {
                const QModelIndex idx = folderModel.index(i);
                if (folderModel.data(idx, FolderModel::IsUnifiedRole).toBool()
                    && folderModel.data(idx, FolderModel::RoleTypeRole).toString() == QStringLiteral("inbox")) {
                    totalUnread = folderModel.data(idx, FolderModel::UnreadCountRole).toInt();
                    break;
                }
            }
            tray->setToolTip(totalUnread > 0
                                 ? QStringLiteral("Pelliper (%1 unread)").arg(totalUnread)
                                 : QStringLiteral("Pelliper"));
            if (!appSettings.trayUnreadBadge() || totalUnread <= 0) {
                tray->setIcon(trayIcon);
                return;
            }
            QPixmap pm = trayIcon.pixmap(64, 64);
            if (pm.isNull()) {
                pm = QPixmap(64, 64);
                pm.fill(Qt::transparent);
            }
            QPainter p(&pm);
            p.setRenderHint(QPainter::Antialiasing);
            p.setBrush(QColor(QStringLiteral("#dc2626")));
            p.setPen(Qt::NoPen);
            p.drawEllipse(28, 28, 34, 34);
            p.setPen(Qt::white);
            QFont f = p.font();
            f.setBold(true);
            f.setPixelSize(totalUnread > 99 ? 16 : 20);
            p.setFont(f);
            const QString txt = totalUnread > 99 ? QStringLiteral("99+") : QString::number(totalUnread);
            p.drawText(QRect(28, 28, 34, 34), Qt::AlignCenter, txt);
            p.end();
            tray->setIcon(QIcon(pm));
        };

        QObject::connect(&daemonClient, &DaemonClient::notificationReceived, tray, [updateTrayBadge](const QString &method, const QJsonObject &) {
            if (method == QStringLiteral("folder.updated")) {
                updateTrayBadge();
            }
        });
        QObject::connect(&appSettings, &AppSettings::trayUnreadBadgeChanged, tray, updateTrayBadge);
    }

    QObject::connect(&app, &QCoreApplication::aboutToQuit, &app, [&appSettings, &daemonClient]() {
        if (appSettings.quitDaemonOnExit()) {
            daemonClient.shutdownDaemon();
        }
    });

    return app.exec();
}
