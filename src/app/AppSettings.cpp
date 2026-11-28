#include "AppSettings.h"

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
{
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
