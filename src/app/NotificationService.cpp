#include "NotificationService.h"
#include "../ipc/DaemonClient.h"

#include <KLocalizedString>
#include <KNotification>
#include <QJsonArray>

NotificationService::NotificationService(DaemonClient *client, QObject *parent)
    : QObject(parent)
{
    connect(client, &DaemonClient::notificationReceived, this, &NotificationService::onNotification);
}

void NotificationService::onNotification(const QString &method, const QJsonObject &params)
{
    if (method != QStringLiteral("message.new")) {
        return;
    }

    const QJsonArray summaries = params.value(QStringLiteral("summaries")).toArray();
    QJsonArray unreadSummaries;
    for (const auto &v : summaries) {
        const QJsonObject obj = v.toObject();
        if ((obj.value(QStringLiteral("flags_bitmask")).toInt() & 1) != 0) {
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
    const QString subject = first.value(QStringLiteral("subject")).toString(i18n("New email"));
    const QString snippet = first.value(QStringLiteral("snippet")).toString();

    auto *notif = new KNotification(QStringLiteral("new-mail"), KNotification::CloseOnTimeout, this);
    notif->setTitle(unreadSummaries.size() > 1
                        ? i18np("1 new message", "%1 new messages", unreadSummaries.size())
                        : subject);
    notif->setText(snippet.isEmpty() ? subject : snippet);
    notif->setIconName(QStringLiteral("mail-receive"));

    auto *openAction = notif->addAction(i18n("Open"));
    connect(openAction, &KNotificationAction::activated, this, &NotificationService::openWindowRequested);

    notif->sendEvent();
}
