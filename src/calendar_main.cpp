#include <QApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickImageProvider>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QTimer>
#include <QWindow>

#include "app/AppSettings.h"
#include "app/CalendarController.h"
#include "app/ThemePalette.h"
#include "ipc/DaemonClient.h"

#ifndef PELLIPER_VERSION
#define PELLIPER_VERSION "0.2.1"
#endif

namespace {

QImage renderCalendarDateImage(const QDate &date, int size)
{
    const int s = qMax(32, size);
    QImage img(s, s, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal scale = s / 128.0;
    p.scale(scale, scale);

    QPainterPath squircle;
    squircle.addRoundedRect(QRectF(8.0, 8.0, 112.0, 112.0), 28.0, 28.0);

    p.save();
    p.setClipPath(squircle);
    p.fillRect(QRectF(8.0, 8.0, 112.0, 112.0), QColor(QStringLiteral("#ffffff")));
    p.fillRect(QRectF(8.0, 8.0, 112.0, 36.0), QColor(QStringLiteral("#ef4444")));
    p.restore();

    p.setPen(QPen(QColor(QStringLiteral("#cbd5e1")), 1.5));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(8.75, 8.75, 110.5, 110.5), 27.25, 27.25);

    QFont monthFont = p.font();
    monthFont.setBold(true);
    monthFont.setPixelSize(16);
    monthFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.5);
    p.setFont(monthFont);
    p.setPen(QColor(QStringLiteral("#ffffff")));
    p.drawText(QRectF(8.0, 10.0, 112.0, 32.0), Qt::AlignCenter,
               date.toString(QStringLiteral("MMM")).toUpper());

    QFont dayFont = p.font();
    dayFont.setBold(true);
    dayFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.0);
    dayFont.setPixelSize(52);
    p.setFont(dayFont);
    p.setPen(QColor(QStringLiteral("#1e293b")));
    p.drawText(QRectF(8.0, 44.0, 112.0, 74.0), Qt::AlignCenter, QString::number(date.day()));

    p.end();
    return img;
}

QIcon makeCalendarDateIcon(const QDate &date)
{
    QIcon icon;
    for (int sz : {32, 64, 128, 256}) {
        icon.addPixmap(QPixmap::fromImage(renderCalendarDateImage(date, sz)));
    }
    return icon;
}

void writeUserCalendarDateIcons(const QDate &date)
{
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (dataDir.isEmpty()) {
        return;
    }
    const QString hicolorDir = dataDir + QStringLiteral("/icons/hicolor");

    // Ensure hicolor index.theme exists in user data dir so XDG icon lookup prioritizes user icons
    const QString indexThemePath = hicolorDir + QStringLiteral("/index.theme");
    if (!QFile::exists(indexThemePath)) {
        QDir().mkpath(hicolorDir);
        QFile themeFile(indexThemePath);
        if (themeFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            themeFile.write(
                "[Icon Theme]\n"
                "Name=Hicolor\n"
                "Comment=Fallback icon theme\n"
                "Hidden=true\n"
                "Directories=64x64/apps,128x128/apps,256x256/apps,scalable/apps\n\n"
                "[64x64/apps]\nSize=64\nContext=Applications\nType=Threshold\n\n"
                "[128x128/apps]\nSize=128\nContext=Applications\nType=Threshold\n\n"
                "[256x256/apps]\nSize=256\nContext=Applications\nType=Threshold\n\n"
                "[scalable/apps]\nMinSize=16\nSize=128\nMaxSize=512\nContext=Applications\nType=Scalable\n");
        }
    }

    // Write pre-rendered PNGs (reliable across QtSvg/Cutefish/KDE/GNOME docks)
    for (int sz : {64, 128, 256}) {
        const QString pngDir = hicolorDir + QStringLiteral("/%1x%1/apps").arg(sz);
        QDir().mkpath(pngDir);
        renderCalendarDateImage(date, sz).save(
            pngDir + QStringLiteral("/com.pelliper.Calendar.png"), "PNG");
    }

    // Also write scalable SVG
    const QString svgDir = hicolorDir + QStringLiteral("/scalable/apps");
    QDir().mkpath(svgDir);
    QFile f(svgDir + QStringLiteral("/com.pelliper.Calendar.svg"));
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        const QString monthText = date.toString(QStringLiteral("MMM")).toUpper();
        const QString dayText = QString::number(date.day());
        const QString svg = QStringLiteral(
            "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 128 128\" width=\"128\" height=\"128\">\n"
            "  <defs>\n"
            "    <clipPath id=\"squircle\">\n"
            "      <rect x=\"8\" y=\"8\" width=\"112\" height=\"112\" rx=\"28\"/>\n"
            "    </clipPath>\n"
            "  </defs>\n"
            "  <g clip-path=\"url(#squircle)\">\n"
            "    <rect x=\"8\" y=\"8\" width=\"112\" height=\"112\" fill=\"#ffffff\"/>\n"
            "    <rect x=\"8\" y=\"8\" width=\"112\" height=\"36\" fill=\"#ef4444\"/>\n"
            "  </g>\n"
            "  <rect x=\"8.75\" y=\"8.75\" width=\"110.5\" height=\"110.5\" rx=\"27.25\" fill=\"none\" stroke=\"#cbd5e1\" stroke-width=\"1.5\"/>\n"
            "  <text x=\"64\" y=\"33\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"16\" font-weight=\"700\" letter-spacing=\"1.5\" fill=\"#ffffff\">%1</text>\n"
            "  <text x=\"64\" y=\"97\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"52\" font-weight=\"700\" fill=\"#1e293b\">%2</text>\n"
            "</svg>\n").arg(monthText, dayText);
        f.write(svg.toUtf8());
    }

    const QString gtkCacheBin = QStandardPaths::findExecutable(QStringLiteral("gtk-update-icon-cache"));
    if (!gtkCacheBin.isEmpty()) {
        QProcess::startDetached(gtkCacheBin, { QStringLiteral("-f"), QStringLiteral("-t"), hicolorDir });
    }
}

class TodayCalendarIconProvider : public QQuickImageProvider
{
public:
    TodayCalendarIconProvider()
        : QQuickImageProvider(QQuickImageProvider::Image)
    {
    }

    QImage requestImage(const QString &, QSize *size, const QSize &requestedSize) override
    {
        const int side = (requestedSize.isValid() && requestedSize.width() > 0)
            ? qMax(requestedSize.width(), requestedSize.height())
            : 128;
        const QImage img = renderCalendarDateImage(QDate::currentDate(), side);
        if (size) {
            *size = img.size();
        }
        return img;
    }
};

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("Pelliper"));
    QCoreApplication::setApplicationName(QStringLiteral("pelliper-calendar"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Calendar"));
    QCoreApplication::setApplicationVersion(QStringLiteral(PELLIPER_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("com.pelliper.Calendar"));

    auto updateTodayIcon = [&app]() {
        const QDate today = QDate::currentDate();
        app.setWindowIcon(makeCalendarDateIcon(today));
        writeUserCalendarDateIcons(today);
    };
    updateTodayIcon();

    // Refresh window and desktop icon automatically after midnight
    QTimer midnightTimer;
    midnightTimer.setSingleShot(true);
    auto scheduleMidnightRefresh = [&midnightTimer]() {
        const QDateTime now = QDateTime::currentDateTime();
        const QDateTime nextMidnight(now.date().addDays(1), QTime(0, 0, 5));
        const qint64 msecs = qMax<qint64>(1000, now.msecsTo(nextMidnight));
        midnightTimer.start(static_cast<int>(qMin<qint64>(msecs, 86400000)));
    };
    scheduleMidnightRefresh();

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

    PelliperTheme::installDarkFallbackPalette(app);

    AppSettings appSettings;
    DaemonClient daemonClient;
    CalendarController calendarController(&daemonClient);
    daemonClient.connectToDaemon();

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("todayicon"), new TodayCalendarIconProvider);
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

    // Explicitly apply the live-date icon to the created QWindow (sets _NET_WM_ICON on X11)
    for (QObject *obj : engine.rootObjects()) {
        if (auto *win = qobject_cast<QWindow *>(obj)) {
            win->setIcon(app.windowIcon());
        }
    }

    QObject::connect(&midnightTimer, &QTimer::timeout, &app, [&updateTodayIcon, &scheduleMidnightRefresh, &engine, &app]() {
        updateTodayIcon();
        for (QObject *obj : engine.rootObjects()) {
            if (auto *win = qobject_cast<QWindow *>(obj)) {
                win->setIcon(app.windowIcon());
            }
        }
        scheduleMidnightRefresh();
    });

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
