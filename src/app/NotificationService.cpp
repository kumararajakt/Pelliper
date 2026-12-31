#include "NotificationService.h"
#include "AppSettings.h"
#include "../ipc/DaemonClient.h"

#include <QJsonArray>

#ifdef PELLIPER_USE_KDE
#include <KLocalizedString>
#include <KNotification>
#else
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QStringList>
#include <QVariantMap>
#endif

NotificationService::NotificationService(DaemonClient *client, AppSettings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    connect(client, &DaemonClient::notificationReceived, this, &NotificationService::onNotification);

#ifndef PELLIPER_USE_KDE
    QDBusConnection::sessionBus().connect(
        QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("ActionInvoked"),
        this,
        SLOT(onDbusActionInvoked(uint,QString)));
#endif
}

void NotificationService::onNotification(const QString &method, const QJsonObject &params)
{
    if (method != QStringLiteral("message.new")) {
        return;
    }

    const bool importantOnly = m_settings && m_settings->notificationScope() == QStringLiteral("important");
    const bool playSound = !m_settings || m_settings->notificationSound();

    const QJsonArray summaries = params.value(QStringLiteral("summaries")).toArray();
    QJsonArray unreadSummaries;
    for (const auto &v : summaries) {
        const QJsonObject obj = v.toObject();
        const int flags = obj.value(QStringLiteral("flags_bitmask")).toInt();
        if ((flags & 1) != 0) {
            continue;
        }
        if (importantOnly && (flags & 2) == 0) {
            continue;
        }
        const QString key = QStringLiteral("%1|%2|%3|%4")
                                .arg(obj.value(QStringLiteral("account_id")).toInteger())
                                .arg(obj.value(QStringLiteral("date_ts")).toInteger())
                                .arg(obj.value(QStringLiteral("thread_id")).toString(),
                                     obj.value(QStringLiteral("subject")).toString());
        if (m_notifiedKeys.contains(key)) {
            continue;
        }
        if (m_notifiedKeys.size() > 500) {
            m_notifiedKeys.clear();
        }
        m_notifiedKeys.insert(key);
        unreadSummaries.append(obj);
    }
    if (unreadSummaries.isEmpty()) {
        return;
    }

    const QJsonObject first = unreadSummaries.first().toObject();

#ifdef PELLIPER_USE_KDE
    const QString subject = first.value(QStringLiteral("subject")).toString(i18n("New email"));
    const QString snippet = first.value(QStringLiteral("snippet")).toString();

    auto *notif = new KNotification(QStringLiteral("new-mail"), KNotification::CloseOnTimeout, this);
    notif->setTitle(unreadSummaries.size() > 1
                        ? i18np("1 new message", "%1 new messages", unreadSummaries.size())
                        : subject);
    notif->setText(snippet.isEmpty() ? subject : snippet);
    notif->setIconName(QStringLiteral("mail-receive"));
    if (!playSound) {
        notif->setHint(QStringLiteral("suppress-sound"), true);
    }

    auto *openAction = notif->addAction(i18n("Open"));
    connect(openAction, &KNotificationAction::activated, this, &NotificationService::openWindowRequested);

    notif->sendEvent();
#else
    const QString subject = first.value(QStringLiteral("subject")).toString(tr("New email"));
    const QString snippet = first.value(QStringLiteral("snippet")).toString();
    const QString title = unreadSummaries.size() > 1
                              ? tr("%n new message(s)", "", static_cast<int>(unreadSummaries.size()))
                              : subject;
    const QString body = snippet.isEmpty() ? subject : snippet;

    QDBusInterface iface(QStringLiteral("org.freedesktop.Notifications"),
                         QStringLiteral("/org/freedesktop/Notifications"),
                         QStringLiteral("org.freedesktop.Notifications"),
                         QDBusConnection::sessionBus());
    if (!iface.isValid()) {
        return;
    }

    const QStringList actions = {QStringLiteral("default"), tr("Open")};
    QVariantMap hints = {{QStringLiteral("desktop-entry"), QStringLiteral("com.pelliper.Pelliper")}};
    if (!playSound) {
        hints.insert(QStringLiteral("suppress-sound"), true);
    }
    const QDBusReply<uint> reply = iface.call(QStringLiteral("Notify"),
                                              QStringLiteral("Pelliper"),
                                              m_lastNotificationId,
                                              QStringLiteral("mail-receive"),
                                              title,
                                              body,
                                              actions,
                                              hints,
                                              5000);
    if (reply.isValid()) {
        m_lastNotificationId = reply.value();
    }
#endif
}

#ifndef PELLIPER_USE_KDE
void NotificationService::onDbusActionInvoked(uint id, const QString &actionKey)
{
    if (id == m_lastNotificationId && actionKey == QStringLiteral("default")) {
        Q_EMIT openWindowRequested();
    }
}
#endif
