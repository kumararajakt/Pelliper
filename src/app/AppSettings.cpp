#include "AppSettings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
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
