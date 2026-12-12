#include "AppSettings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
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
