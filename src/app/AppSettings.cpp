#include "AppSettings.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QMap>
#include <QNetworkProxy>
#include <QProcess>
#include <QStandardPaths>
#include <QTextStream>

namespace {
constexpr auto kDesktopId = "com.pelliper.Pelliper.desktop";
}

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
{
    refreshDefaultMailClient();
    applyNetworkProxy();
}

QString AppSettings::folderMode() const
{
    return m_settings.value(QStringLiteral("ui/folderMode"), QStringLiteral("unified")).toString();
}

void AppSettings::setFolderMode(const QString &mode)
{
    const QString normalized = (mode == QStringLiteral("all")) ? QStringLiteral("all") : QStringLiteral("unified");
    if (folderMode() == normalized) {
        return;
    }
    m_settings.setValue(QStringLiteral("ui/folderMode"), normalized);
    Q_EMIT folderModeChanged();
}

bool AppSettings::showBodyPreview() const
{
    return m_settings.value(QStringLiteral("ui/showBodyPreview"), true).toBool();
}

void AppSettings::setShowBodyPreview(bool show)
{
    if (showBodyPreview() == show) {
        return;
    }
    m_settings.setValue(QStringLiteral("ui/showBodyPreview"), show);
    Q_EMIT showBodyPreviewChanged();
}

int AppSettings::undoSendSecs() const
{
    return m_settings.value(QStringLiteral("compose/undoSendSecs"), 5).toInt();
}

void AppSettings::setUndoSendSecs(int secs)
{
    if (undoSendSecs() == secs) {
        return;
    }
    m_settings.setValue(QStringLiteral("compose/undoSendSecs"), secs);
    Q_EMIT undoSendSecsChanged();
}

int AppSettings::windowWidth() const
{
    return qMax(320, m_settings.value(QStringLiteral("ui/windowWidth"), 1200).toInt());
}

void AppSettings::setWindowWidth(int width)
{
    const int clamped = qMax(320, width);
    if (windowWidth() == clamped) {
        return;
    }
    m_settings.setValue(QStringLiteral("ui/windowWidth"), clamped);
    Q_EMIT windowGeometryChanged();
}

int AppSettings::windowHeight() const
{
    return qMax(420, m_settings.value(QStringLiteral("ui/windowHeight"), 760).toInt());
}

void AppSettings::setWindowHeight(int height)
{
    const int clamped = qMax(420, height);
    if (windowHeight() == clamped) {
        return;
    }
    m_settings.setValue(QStringLiteral("ui/windowHeight"), clamped);
    Q_EMIT windowGeometryChanged();
}

bool AppSettings::windowMaximized() const
{
    return m_settings.value(QStringLiteral("ui/windowMaximized"), false).toBool();
}

void AppSettings::setWindowMaximized(bool maximized)
{
    if (windowMaximized() == maximized) {
        return;
    }
    m_settings.setValue(QStringLiteral("ui/windowMaximized"), maximized);
    Q_EMIT windowGeometryChanged();
}

void AppSettings::refreshDefaultMailClient()
{
    QProcess proc;
    proc.start(QStringLiteral("xdg-mime"),
               {QStringLiteral("query"), QStringLiteral("default"), QStringLiteral("x-scheme-handler/mailto")});
    bool isDefault = false;
    if (proc.waitForFinished(1500) && proc.exitCode() == 0) {
        const QString handler = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
        isDefault = (handler == QLatin1String(kDesktopId) || handler == QLatin1String("pelliper.desktop"));
    }
    if (m_isDefaultMailClient != isDefault) {
        m_isDefaultMailClient = isDefault;
        Q_EMIT defaultMailClientChanged();
    }
}

void AppSettings::setAsDefaultMailClient()
{
    if (QStandardPaths::locate(QStandardPaths::ApplicationsLocation, QLatin1String(kDesktopId)).isEmpty()) {
        const QString appsDir = QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation);
        if (!appsDir.isEmpty()) {
            QDir().mkpath(appsDir);
            QFile desktopFile(appsDir + QLatin1Char('/') + QLatin1String(kDesktopId));
            if (desktopFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
                QTextStream out(&desktopFile);
                out << "[Desktop Entry]\n"
                    << "Name=Pelliper\n"
                    << "GenericName=Email Client\n"
                    << "Comment=Independent Qt/Kirigami email client backed by pelliper-daemon\n"
                    << "Exec=\"" << QCoreApplication::applicationFilePath() << "\" %u\n"
                    << "Icon=com.pelliper.Pelliper\n"
                    << "Terminal=false\n"
                    << "Type=Application\n"
                    << "Categories=Network;Email;Qt;\n"
                    << "MimeType=x-scheme-handler/mailto;\n"
                    << "StartupNotify=true\n";
            }
        }
    }

    QProcess::execute(QStringLiteral("xdg-settings"),
                      {QStringLiteral("set"), QStringLiteral("default-url-scheme-handler"),
                       QStringLiteral("mailto"), QLatin1String(kDesktopId)});
    QProcess::execute(QStringLiteral("xdg-mime"),
                      {QStringLiteral("default"), QLatin1String(kDesktopId),
                       QStringLiteral("x-scheme-handler/mailto")});

    refreshDefaultMailClient();
}

bool AppSettings::blockRemoteImages() const
{
    return m_settings.value(QStringLiteral("privacy/blockRemoteImages"), true).toBool();
}

void AppSettings::setBlockRemoteImages(bool block)
{
    if (blockRemoteImages() == block) {
        return;
    }
    m_settings.setValue(QStringLiteral("privacy/blockRemoteImages"), block);
    Q_EMIT blockRemoteImagesChanged();
}

QStringList AppSettings::trustedImageSenders() const
{
    return m_settings.value(QStringLiteral("privacy/trustedImageSenders")).toStringList();
}

bool AppSettings::isSenderTrustedForImages(const QString &senderEmail) const
{
    const QString norm = senderEmail.trimmed().toLower();
    if (norm.isEmpty()) {
        return false;
    }
    return trustedImageSenders().contains(norm);
}

void AppSettings::trustSenderForImages(const QString &senderEmail)
{
    const QString norm = senderEmail.trimmed().toLower();
    if (norm.isEmpty()) {
        return;
    }
    QStringList list = trustedImageSenders();
    if (!list.contains(norm)) {
        list.append(norm);
        m_settings.setValue(QStringLiteral("privacy/trustedImageSenders"), list);
        Q_EMIT trustedImageSendersChanged();
    }
}

void AppSettings::untrustSenderForImages(const QString &senderEmail)
{
    const QString norm = senderEmail.trimmed().toLower();
    if (norm.isEmpty()) {
        return;
    }
    QStringList list = trustedImageSenders();
    if (list.removeAll(norm) > 0) {
        m_settings.setValue(QStringLiteral("privacy/trustedImageSenders"), list);
        Q_EMIT trustedImageSendersChanged();
    }
}

bool AppSettings::sidebarCollapsed() const
{
    return m_settings.value(QStringLiteral("ui/sidebarCollapsed"), false).toBool();
}

void AppSettings::setSidebarCollapsed(bool collapsed)
{
    if (sidebarCollapsed() == collapsed) {
        return;
    }
    m_settings.setValue(QStringLiteral("ui/sidebarCollapsed"), collapsed);
    Q_EMIT sidebarCollapsedChanged();
}

QString AppSettings::rowDensity() const
{
    return m_settings.value(QStringLiteral("ui/rowDensity"), QStringLiteral("comfortable")).toString();
}

void AppSettings::setRowDensity(const QString &density)
{
    const QString norm = (density == QStringLiteral("compact")) ? QStringLiteral("compact") : QStringLiteral("comfortable");
    if (rowDensity() == norm) {
        return;
    }
    m_settings.setValue(QStringLiteral("ui/rowDensity"), norm);
    Q_EMIT rowDensityChanged();
}

int AppSettings::previewLines() const
{
    return qBound(0, m_settings.value(QStringLiteral("ui/previewLines"), 1).toInt(), 3);
}

void AppSettings::setPreviewLines(int lines)
{
    const int clamped = qBound(0, lines, 3);
    if (previewLines() == clamped) {
        return;
    }
    m_settings.setValue(QStringLiteral("ui/previewLines"), clamped);
    Q_EMIT previewLinesChanged();
}

bool AppSettings::groupByDate() const
{
    return m_settings.value(QStringLiteral("ui/groupByDate"), true).toBool();
}

void AppSettings::setGroupByDate(bool group)
{
    if (groupByDate() == group) {
        return;
    }
    m_settings.setValue(QStringLiteral("ui/groupByDate"), group);
    Q_EMIT groupByDateChanged();
}

QVariantList AppSettings::savedSearches() const
{
    const QString raw = m_settings.value(QStringLiteral("ui/savedSearchesJson")).toString();
    if (raw.isEmpty()) {
        return {};
    }
    const QJsonArray arr = QJsonDocument::fromJson(raw.toUtf8()).array();
    QVariantList out;
    for (const auto &v : arr) {
        out.append(v.toObject().toVariantMap());
    }
    return out;
}

void AppSettings::addSavedSearch(const QString &name, const QString &query)
{
    const QString q = query.trimmed();
    if (q.isEmpty()) {
        return;
    }
    const QString n = name.trimmed().isEmpty() ? q : name.trimmed();
    QJsonArray arr = QJsonDocument::fromJson(
        m_settings.value(QStringLiteral("ui/savedSearchesJson")).toString().toUtf8()).array();
    QJsonObject obj;
    obj.insert(QStringLiteral("name"), n);
    obj.insert(QStringLiteral("query"), q);
    arr.append(obj);
    m_settings.setValue(QStringLiteral("ui/savedSearchesJson"), QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
    Q_EMIT savedSearchesChanged();
}

void AppSettings::removeSavedSearch(int index)
{
    QJsonArray arr = QJsonDocument::fromJson(
        m_settings.value(QStringLiteral("ui/savedSearchesJson")).toString().toUtf8()).array();
    if (index < 0 || index >= arr.size()) {
        return;
    }
    arr.removeAt(index);
    m_settings.setValue(QStringLiteral("ui/savedSearchesJson"), QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
    Q_EMIT savedSearchesChanged();
}

QStringList AppSettings::hiddenFolders() const
{
    return m_settings.value(QStringLiteral("ui/hiddenFolders")).toStringList();
}

bool AppSettings::isFolderHidden(const QString &fullPath) const
{
    return hiddenFolders().contains(fullPath);
}

void AppSettings::toggleFolderHidden(const QString &fullPath)
{
    if (fullPath.isEmpty()) {
        return;
    }
    QStringList list = hiddenFolders();
    if (list.contains(fullPath)) {
        list.removeAll(fullPath);
    } else {
        list.append(fullPath);
    }
    m_settings.setValue(QStringLiteral("ui/hiddenFolders"), list);
    Q_EMIT hiddenFoldersChanged();
}

bool AppSettings::signatureSeparator() const
{
    return m_settings.value(QStringLiteral("compose/signatureSeparator"), true).toBool();
}

void AppSettings::setSignatureSeparator(bool sep)
{
    if (signatureSeparator() == sep) return;
    m_settings.setValue(QStringLiteral("compose/signatureSeparator"), sep);
    Q_EMIT signatureSeparatorChanged();
}

QVariantList AppSettings::namedSignatures() const
{
    const QString raw = m_settings.value(QStringLiteral("compose/namedSignaturesJson")).toString();
    if (raw.isEmpty()) return {};
    const QJsonArray arr = QJsonDocument::fromJson(raw.toUtf8()).array();
    QVariantList out;
    for (const auto &v : arr) {
        out.append(v.toObject().toVariantMap());
    }
    return out;
}

void AppSettings::addNamedSignature(qint64 accountId, const QString &name, const QString &body)
{
    if (name.trimmed().isEmpty() && body.trimmed().isEmpty()) return;
    QJsonArray arr = QJsonDocument::fromJson(
        m_settings.value(QStringLiteral("compose/namedSignaturesJson")).toString().toUtf8()).array();
    QJsonObject obj;
    obj.insert(QStringLiteral("accountId"), accountId);
    obj.insert(QStringLiteral("name"), name.trimmed().isEmpty() ? QStringLiteral("Signature") : name.trimmed());
    obj.insert(QStringLiteral("body"), body);
    arr.append(obj);
    m_settings.setValue(QStringLiteral("compose/namedSignaturesJson"),
                        QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
    Q_EMIT namedSignaturesChanged();
}

void AppSettings::removeNamedSignature(int index)
{
    QJsonArray arr = QJsonDocument::fromJson(
        m_settings.value(QStringLiteral("compose/namedSignaturesJson")).toString().toUtf8()).array();
    if (index < 0 || index >= arr.size()) return;
    arr.removeAt(index);
    m_settings.setValue(QStringLiteral("compose/namedSignaturesJson"),
                        QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
    Q_EMIT namedSignaturesChanged();
}

bool AppSettings::attachmentReminder() const
{
    return m_settings.value(QStringLiteral("compose/attachmentReminder"), true).toBool();
}

void AppSettings::setAttachmentReminder(bool enabled)
{
    if (attachmentReminder() == enabled) return;
    m_settings.setValue(QStringLiteral("compose/attachmentReminder"), enabled);
    Q_EMIT attachmentReminderChanged();
}

bool AppSettings::spellCheckEnabled() const
{
    return m_settings.value(QStringLiteral("compose/spellCheckEnabled"), true).toBool();
}

void AppSettings::setSpellCheckEnabled(bool enabled)
{
    if (spellCheckEnabled() == enabled) return;
    m_settings.setValue(QStringLiteral("compose/spellCheckEnabled"), enabled);
    Q_EMIT spellCheckEnabledChanged();
}

QStringList AppSettings::checkSpelling(const QString &text) const
{
    if (!spellCheckEnabled() || text.trimmed().isEmpty()) {
        return {};
    }
    QProcess proc;
    proc.start(QStringLiteral("hunspell"), {QStringLiteral("-l")});
    if (!proc.waitForStarted(400)) {
        return {};
    }
    proc.write(text.toUtf8());
    proc.closeWriteChannel();
    if (!proc.waitForFinished(1500)) {
        proc.kill();
        return {};
    }
    const QString out = QString::fromUtf8(proc.readAllStandardOutput());
    QStringList words = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    words.removeDuplicates();
    return words;
}

QString AppSettings::shrinkImageAttachment(const QString &localPath, int maxDim) const
{
    QImage img(localPath);
    if (img.isNull() || (img.width() <= maxDim && img.height() <= maxDim)) {
        return localPath;
    }
    const QImage scaled = img.scaled(maxDim, maxDim, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    const QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
        + QStringLiteral("/resized");
    QDir().mkpath(cacheDir);
    const QFileInfo fi(localPath);
    const QString dest = cacheDir + QLatin1Char('/') + fi.completeBaseName() + QStringLiteral("_resized.jpg");
    if (scaled.save(dest, "JPEG", 85)) {
        return dest;
    }
    return localPath;
}

QString AppSettings::markReadDelay() const
{
    return m_settings.value(QStringLiteral("ui/markReadDelay"), QStringLiteral("immediately")).toString();
}

void AppSettings::setMarkReadDelay(const QString &delay)
{
    if (markReadDelay() == delay) return;
    m_settings.setValue(QStringLiteral("ui/markReadDelay"), delay);
    Q_EMIT markReadDelayChanged();
}

QString AppSettings::clockFormat() const
{
    return m_settings.value(QStringLiteral("ui/clockFormat"), QStringLiteral("12h")).toString();
}

void AppSettings::setClockFormat(const QString &fmt)
{
    const QString norm = (fmt == QStringLiteral("24h")) ? QStringLiteral("24h") : QStringLiteral("12h");
    if (clockFormat() == norm) return;
    m_settings.setValue(QStringLiteral("ui/clockFormat"), norm);
    Q_EMIT clockFormatChanged();
}

double AppSettings::textScale() const
{
    return qBound(0.8, m_settings.value(QStringLiteral("ui/textScale"), 1.0).toDouble(), 1.5);
}

void AppSettings::setTextScale(double scale)
{
    const double clamped = qBound(0.8, scale, 1.5);
    if (qFuzzyCompare(textScale(), clamped)) return;
    m_settings.setValue(QStringLiteral("ui/textScale"), clamped);
    Q_EMIT textScaleChanged();
}

bool AppSettings::closeToTray() const
{
    return m_settings.value(QStringLiteral("ui/closeToTray"), true).toBool();
}

void AppSettings::setCloseToTray(bool close)
{
    if (closeToTray() == close) return;
    m_settings.setValue(QStringLiteral("ui/closeToTray"), close);
    Q_EMIT closeToTrayChanged();
}

bool AppSettings::quitDaemonOnExit() const
{
    return m_settings.value(QStringLiteral("ui/quitDaemonOnExit"), false).toBool();
}

void AppSettings::setQuitDaemonOnExit(bool quit)
{
    if (quitDaemonOnExit() == quit) return;
    m_settings.setValue(QStringLiteral("ui/quitDaemonOnExit"), quit);
    Q_EMIT quitDaemonOnExitChanged();
}

bool AppSettings::startMinimized() const
{
    return m_settings.value(QStringLiteral("ui/startMinimized"), false).toBool();
}

void AppSettings::setStartMinimized(bool minimized)
{
    if (startMinimized() == minimized) return;
    m_settings.setValue(QStringLiteral("ui/startMinimized"), minimized);
    Q_EMIT startMinimizedChanged();
}

bool AppSettings::launchAtLogin() const
{
    const QString autostartPath = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
        + QStringLiteral("/autostart/") + QLatin1String(kDesktopId);
    return QFile::exists(autostartPath);
}

void AppSettings::setLaunchAtLogin(bool launch)
{
    const QString autostartDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)
        + QStringLiteral("/autostart");
    const QString autostartPath = autostartDir + QLatin1Char('/') + QLatin1String(kDesktopId);
    if (launch) {
        QDir().mkpath(autostartDir);
        QFile f(autostartPath);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            QTextStream out(&f);
            out << "[Desktop Entry]\n"
                << "Name=Pelliper\n"
                << "Type=Application\n"
                << "Exec=\"" << QCoreApplication::applicationFilePath() << "\"\n"
                << "Icon=com.pelliper.Pelliper\n"
                << "X-GNOME-Autostart-enabled=true\n";
        }
    } else {
        QFile::remove(autostartPath);
    }
    Q_EMIT launchAtLoginChanged();
}

QString AppSettings::downloadDir() const
{
    return m_settings.value(QStringLiteral("ui/downloadDir"),
                            QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)).toString();
}

void AppSettings::setDownloadDir(const QString &dir)
{
    if (downloadDir() == dir) return;
    m_settings.setValue(QStringLiteral("ui/downloadDir"), dir);
    Q_EMIT downloadDirChanged();
}

bool AppSettings::notificationSound() const
{
    return m_settings.value(QStringLiteral("notifications/sound"), true).toBool();
}

void AppSettings::setNotificationSound(bool sound)
{
    if (notificationSound() == sound) return;
    m_settings.setValue(QStringLiteral("notifications/sound"), sound);
    Q_EMIT notificationSoundChanged();
}

bool AppSettings::trayUnreadBadge() const
{
    return m_settings.value(QStringLiteral("notifications/trayUnreadBadge"), true).toBool();
}

void AppSettings::setTrayUnreadBadge(bool badge)
{
    if (trayUnreadBadge() == badge) return;
    m_settings.setValue(QStringLiteral("notifications/trayUnreadBadge"), badge);
    Q_EMIT trayUnreadBadgeChanged();
}

QString AppSettings::notificationScope() const
{
    return m_settings.value(QStringLiteral("notifications/scope"), QStringLiteral("all")).toString();
}

void AppSettings::setNotificationScope(const QString &scope)
{
    const QString norm = (scope == QStringLiteral("important")) ? QStringLiteral("important") : QStringLiteral("all");
    if (notificationScope() == norm) return;
    m_settings.setValue(QStringLiteral("notifications/scope"), norm);
    Q_EMIT notificationScopeChanged();
}

bool AppSettings::proxyEnabled() const
{
    return m_settings.value(QStringLiteral("network/proxyEnabled"), false).toBool();
}

void AppSettings::setProxyEnabled(bool enabled)
{
    if (proxyEnabled() == enabled) return;
    m_settings.setValue(QStringLiteral("network/proxyEnabled"), enabled);
    applyNetworkProxy();
    Q_EMIT proxyChanged();
}

QString AppSettings::proxyType() const
{
    return m_settings.value(QStringLiteral("network/proxyType"), QStringLiteral("http")).toString();
}

void AppSettings::setProxyType(const QString &type)
{
    const QString norm = (type == QStringLiteral("socks5")) ? QStringLiteral("socks5") : QStringLiteral("http");
    if (proxyType() == norm) return;
    m_settings.setValue(QStringLiteral("network/proxyType"), norm);
    applyNetworkProxy();
    Q_EMIT proxyChanged();
}

QString AppSettings::proxyHost() const
{
    return m_settings.value(QStringLiteral("network/proxyHost")).toString();
}

void AppSettings::setProxyHost(const QString &host)
{
    if (proxyHost() == host) return;
    m_settings.setValue(QStringLiteral("network/proxyHost"), host);
    applyNetworkProxy();
    Q_EMIT proxyChanged();
}

int AppSettings::proxyPort() const
{
    return m_settings.value(QStringLiteral("network/proxyPort"), 8080).toInt();
}

void AppSettings::setProxyPort(int port)
{
    if (proxyPort() == port) return;
    m_settings.setValue(QStringLiteral("network/proxyPort"), port);
    applyNetworkProxy();
    Q_EMIT proxyChanged();
}

void AppSettings::applyNetworkProxy() const
{
    if (!proxyEnabled() || proxyHost().trimmed().isEmpty()) {
        QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
        return;
    }
    const auto type = (proxyType() == QStringLiteral("socks5"))
        ? QNetworkProxy::Socks5Proxy
        : QNetworkProxy::HttpProxy;
    QNetworkProxy::setApplicationProxy(QNetworkProxy(type, proxyHost().trimmed(), static_cast<quint16>(proxyPort())));
}

static qint64 dirSizeBytes(const QString &path)
{
    qint64 total = 0;
    QDirIterator it(path, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}

QVariantMap AppSettings::storageStats() const
{
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/pelliper");
    const QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/pelliper");
    const qint64 dbBytes = QFileInfo(dataDir + QStringLiteral("/pelliper.db")).size();
    const qint64 cacheBytes = dirSizeBytes(cacheDir);
    QVariantMap out;
    out.insert(QStringLiteral("dataDir"), dataDir);
    out.insert(QStringLiteral("cacheDir"), cacheDir);
    out.insert(QStringLiteral("dbMb"), QString::number(dbBytes / (1024.0 * 1024.0), 'f', 2));
    out.insert(QStringLiteral("cacheMb"), QString::number(cacheBytes / (1024.0 * 1024.0), 'f', 2));
    return out;
}

bool AppSettings::exportDatabaseSnapshot(const QUrl &destUrl) const
{
    const QString src = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/pelliper/pelliper.db");
    const QString dst = destUrl.isLocalFile() ? destUrl.toLocalFile() : destUrl.toString();
    if (dst.isEmpty() || !QFile::exists(src)) return false;
    if (QFile::exists(dst)) QFile::remove(dst);
    return QFile::copy(src, dst);
}

void AppSettings::deleteLocalCache() const
{
    const QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/pelliper");
    QDir(cacheDir).removeRecursively();
    QDir().mkpath(cacheDir);
}

bool AppSettings::launchCalendarApp() const
{
    const QString sibling = QCoreApplication::applicationDirPath() + QStringLiteral("/pelliper-calendar");
    if (QFile::exists(sibling)) {
        return QProcess::startDetached(sibling, {});
    }
    return QProcess::startDetached(QStringLiteral("pelliper-calendar"), {});
}

bool AppSettings::launchContactsApp() const
{
    const QString sibling = QCoreApplication::applicationDirPath() + QStringLiteral("/pelliper-contacts");
    if (QFile::exists(sibling)) {
        return QProcess::startDetached(sibling, {});
    }
    return QProcess::startDetached(QStringLiteral("pelliper-contacts"), {});
}

namespace {
const QMap<QString, QString> &defaultShortcutMap()
{
    static const QMap<QString, QString> defaults = {
        { QStringLiteral("compose"), QStringLiteral("C") },
        { QStringLiteral("reply"), QStringLiteral("R") },
        { QStringLiteral("replyAll"), QStringLiteral("A") },
        { QStringLiteral("forward"), QStringLiteral("F") },
        { QStringLiteral("star"), QStringLiteral("S") },
        { QStringLiteral("toggleRead"), QStringLiteral("U") },
        { QStringLiteral("archive"), QStringLiteral("E") },
        { QStringLiteral("delete"), QStringLiteral("Delete") },
        { QStringLiteral("focusSearch"), QStringLiteral("/") },
        { QStringLiteral("cyclePaneFocus"), QStringLiteral("F6") },
        { QStringLiteral("settings"), QStringLiteral("Ctrl+,") },
        { QStringLiteral("quit"), QStringLiteral("Ctrl+Q") }
    };
    return defaults;
}
} // namespace

QString AppSettings::defaultShortcutFor(const QString &action) const
{
    return defaultShortcutMap().value(action);
}

QString AppSettings::shortcutFor(const QString &action) const
{
    const QString key = QStringLiteral("shortcuts/") + action;
    if (m_settings.contains(key)) {
        return m_settings.value(key).toString();
    }
    return defaultShortcutFor(action);
}

QVariantMap AppSettings::shortcuts() const
{
    QVariantMap out;
    const auto &defaults = defaultShortcutMap();
    for (auto it = defaults.cbegin(); it != defaults.cend(); ++it) {
        out.insert(it.key(), shortcutFor(it.key()));
    }
    return out;
}

void AppSettings::setShortcut(const QString &action, const QString &sequence)
{
    if (!defaultShortcutMap().contains(action)) {
        return;
    }
    const QString trimmed = sequence.trimmed();
    const QString normalized = trimmed.isEmpty()
        ? QString()
        : QKeySequence::fromString(trimmed, QKeySequence::PortableText).toString(QKeySequence::PortableText);
    if (shortcutFor(action) == normalized) {
        return;
    }
    m_settings.setValue(QStringLiteral("shortcuts/") + action, normalized);
    Q_EMIT shortcutsChanged();
}

void AppSettings::resetShortcuts()
{
    m_settings.beginGroup(QStringLiteral("shortcuts"));
    m_settings.remove(QString());
    m_settings.endGroup();
    Q_EMIT shortcutsChanged();
}

QString AppSettings::keyEventToSequence(int key, int modifiers) const
{
    switch (key) {
    case Qt::Key_unknown:
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Meta:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_ScrollLock:
        return {};
    default:
        break;
    }
    const int cleanMods = modifiers & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier | Qt::ShiftModifier);
    int effectiveMods = cleanMods;
    if ((cleanMods == Qt::ShiftModifier) && key >= 0x20 && key <= 0x7e && !QChar(key).isLetter()) {
        effectiveMods = 0;
    }
    return QKeySequence(key | effectiveMods).toString(QKeySequence::PortableText);
}
