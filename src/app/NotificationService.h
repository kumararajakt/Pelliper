#pragma once

#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>

class AppSettings;
class DaemonClient;

class NotificationService : public QObject
{
    Q_OBJECT

public:
    explicit NotificationService(DaemonClient *client, AppSettings *settings = nullptr, QObject *parent = nullptr);

Q_SIGNALS:
    void openWindowRequested();

private Q_SLOTS:
    void onNotification(const QString &method, const QJsonObject &params);
#ifndef PELLIPER_USE_KDE
    void onDbusActionInvoked(uint id, const QString &actionKey);
#endif

private:
    QPointer<AppSettings> m_settings;
    QSet<QString> m_notifiedKeys;
#ifndef PELLIPER_USE_KDE
    uint m_lastNotificationId = 0;
#endif
};
