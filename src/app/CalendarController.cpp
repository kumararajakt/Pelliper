#include "CalendarController.h"
#include "../ipc/DaemonClient.h"

#include <QDesktopServices>
#include <QJsonArray>
#include <QUrl>

CalendarController::CalendarController(DaemonClient *client, QObject *parent)
    : QObject(parent)
    , m_client(client)
{
    connect(m_client, &DaemonClient::responseReceived, this, &CalendarController::onResponse);
    connect(m_client, &DaemonClient::notificationReceived, this, &CalendarController::onNotification);
    connect(m_client, &DaemonClient::connectedChanged, this, [this]() {
        if (m_client->isConnected()) {
            refreshCalendars();
        } else {
            m_syncReqIds.clear();
            if (m_syncing) {
                m_syncing = false;
                Q_EMIT syncingChanged();
            }
        }
    });
}

void CalendarController::refreshCalendars()
{
    m_listCalReqId = m_client->sendRequest(QStringLiteral("calendar.list"));
}

void CalendarController::createCalendar(const QString &name,
                                        const QString &color,
                                        const QString &caldavUrl,
                                        const QString &username,
                                        const QString &password)
{
    QJsonObject params;
    params.insert(QStringLiteral("name"), name.trimmed());
    params.insert(QStringLiteral("color"), color.trimmed());
    params.insert(QStringLiteral("caldav_url"), caldavUrl.trimmed());
    params.insert(QStringLiteral("username"), username.trimmed());
    params.insert(QStringLiteral("password"), password);
    m_client->sendRequest(QStringLiteral("calendar.create"), params);
    refreshCalendars();
}

void CalendarController::deleteCalendar(qint64 calendarId)
{
    QJsonObject params;
    params.insert(QStringLiteral("id"), calendarId);
    m_client->sendRequest(QStringLiteral("calendar.delete"), params);
    refreshCalendars();
    if (m_lastEndTs > m_lastStartTs) {
        loadEvents(m_lastStartTs, m_lastEndTs);
    }
}

void CalendarController::syncCalendar(qint64 calendarId)
{
    QJsonObject params;
    params.insert(QStringLiteral("id"), calendarId);
    const int reqId = m_client->sendRequest(QStringLiteral("calendar.sync"), params);
    if (reqId > 0) {
        m_syncReqIds.insert(reqId);
        if (!m_syncing) {
            m_syncing = true;
            Q_EMIT syncingChanged();
        }
    }
}

void CalendarController::syncAllCalendars()
{
    for (const auto &v : m_calendars) {
        const QVariantMap m = v.toMap();
        if (!m.value(QStringLiteral("is_local")).toBool()) {
            syncCalendar(m.value(QStringLiteral("id")).toLongLong());
        }
    }
}

void CalendarController::startGoogleOAuth(const QString &email)
{
    m_oauthEmail = email.trimmed();
    QJsonObject params;
    params.insert(QStringLiteral("email"), m_oauthEmail);
    m_oauthReqId = m_client->sendRequest(QStringLiteral("calendar.oauth_start"), params);
}

void CalendarController::loadEvents(qint64 startTs, qint64 endTs)
{
    m_lastStartTs = startTs;
    m_lastEndTs = endTs;
    QJsonObject params;
    params.insert(QStringLiteral("start_ts"), startTs);
    params.insert(QStringLiteral("end_ts"), endTs);
    m_listEventsReqId = m_client->sendRequest(QStringLiteral("calendar.list_events"), params);
}

void CalendarController::createEvent(qint64 calendarId,
                                     const QString &title,
                                     const QString &description,
                                     const QString &location,
                                     qint64 startTs,
                                     qint64 endTs,
                                     bool allDay,
                                     int reminderMins)
{
    QJsonObject params;
    if (calendarId > 0) {
        params.insert(QStringLiteral("calendar_id"), calendarId);
    }
    params.insert(QStringLiteral("title"), title.trimmed());
    params.insert(QStringLiteral("description"), description);
    params.insert(QStringLiteral("location"), location.trimmed());
    params.insert(QStringLiteral("start_ts"), startTs);
    params.insert(QStringLiteral("end_ts"), endTs);
    params.insert(QStringLiteral("all_day"), allDay);
    params.insert(QStringLiteral("reminder_mins"), reminderMins);
    m_client->sendRequest(QStringLiteral("calendar.create_event"), params);
    if (m_lastEndTs > m_lastStartTs) {
        loadEvents(m_lastStartTs, m_lastEndTs);
    }
}

void CalendarController::deleteEvent(qint64 eventId)
{
    QJsonObject params;
    params.insert(QStringLiteral("id"), eventId);
    m_client->sendRequest(QStringLiteral("calendar.delete_event"), params);
    if (m_lastEndTs > m_lastStartTs) {
        loadEvents(m_lastStartTs, m_lastEndTs);
    }
}

void CalendarController::importIcsAndRespond(qint64 accountId, const QString &icsText, const QString &rsvpStatus)
{
    m_pendingRsvpAccountId = accountId;
    m_pendingRsvpStatus = rsvpStatus;
    m_pendingRsvpIcs = icsText;
    QJsonObject params;
    params.insert(QStringLiteral("ics"), icsText);
    params.insert(QStringLiteral("rsvp_status"), rsvpStatus);
    m_importReqId = m_client->sendRequest(QStringLiteral("calendar.import_ics"), params);
}

void CalendarController::onResponse(int id, const QJsonObject &result, const QJsonObject &error)
{
    if (id == m_listCalReqId) {
        m_listCalReqId = -1;
        if (error.isEmpty()) {
            QVariantList out;
            const auto arr = result.value(QStringLiteral("calendars")).toArray();
            for (const auto &v : arr) {
                out.append(v.toObject().toVariantMap());
            }
            m_calendars = out;
            Q_EMIT calendarsChanged();
        }
        return;
    }

    if (id == m_listEventsReqId) {
        m_listEventsReqId = -1;
        if (error.isEmpty()) {
            QVariantList out;
            const auto arr = result.value(QStringLiteral("events")).toArray();
            for (const auto &v : arr) {
                out.append(v.toObject().toVariantMap());
            }
            m_events = out;
            Q_EMIT eventsChanged();
        }
        return;
    }

    if (m_syncReqIds.remove(id)) {
        if (m_syncReqIds.isEmpty() && m_syncing) {
            m_syncing = false;
            Q_EMIT syncingChanged();
        }
        if (!error.isEmpty()) {
            Q_EMIT calendarError(error.value(QStringLiteral("message")).toString());
        } else if (m_lastEndTs > m_lastStartTs) {
            loadEvents(m_lastStartTs, m_lastEndTs);
        }
        return;
    }

    if (id == m_oauthReqId) {
        m_oauthReqId = -1;
        if (error.isEmpty()) {
            m_oauthSessionId = result.value(QStringLiteral("session_id")).toString();
            const QString url = result.value(QStringLiteral("auth_url")).toString();
            if (!url.isEmpty()) {
                QDesktopServices::openUrl(QUrl(url));
                Q_EMIT googleOAuthUrlReady(url);
            }
        } else {
            Q_EMIT calendarError(error.value(QStringLiteral("message")).toString());
        }
        return;
    }

    if (id == m_connectGoogleReqId) {
        m_connectGoogleReqId = -1;
        if (m_syncReqIds.isEmpty() && m_syncing) {
            m_syncing = false;
            Q_EMIT syncingChanged();
        }
        if (!error.isEmpty()) {
            Q_EMIT calendarError(error.value(QStringLiteral("message")).toString());
        } else {
            refreshCalendars();
            if (m_lastEndTs > m_lastStartTs) {
                loadEvents(m_lastStartTs, m_lastEndTs);
            }
            Q_EMIT googleCalendarConnected(
                result.value(QStringLiteral("calendars")).toInt(),
                result.value(QStringLiteral("events")).toInt());
        }
        return;
    }

    if (id == m_importReqId) {
        m_importReqId = -1;
        if (error.isEmpty() && !m_pendingRsvpStatus.isEmpty()) {
            const qint64 eventId = result.value(QStringLiteral("event_id")).toInteger();
            QString uid;
            QString summary = QStringLiteral("Event");
            QString organizer;
            const QStringList lines = m_pendingRsvpIcs.split(QLatin1Char('\n'));
            for (const QString &rawLine : lines) {
                const QString line = rawLine.trimmed();
                if (line.startsWith(QStringLiteral("UID:"), Qt::CaseInsensitive)) {
                    uid = line.mid(4).trimmed();
                } else if (line.startsWith(QStringLiteral("SUMMARY:"), Qt::CaseInsensitive)) {
                    summary = line.mid(8).trimmed();
                } else if (line.startsWith(QStringLiteral("ORGANIZER"), Qt::CaseInsensitive)) {
                    const int idx = line.indexOf(QLatin1Char(':'));
                    if (idx > 0) {
                        organizer = line.mid(idx + 1).trimmed();
                        if (organizer.startsWith(QStringLiteral("mailto:"), Qt::CaseInsensitive)) {
                            organizer = organizer.mid(7);
                        }
                    }
                }
            }
            QJsonObject rsvpParams;
            rsvpParams.insert(QStringLiteral("account_id"), m_pendingRsvpAccountId);
            rsvpParams.insert(QStringLiteral("event_id"), eventId);
            rsvpParams.insert(QStringLiteral("uid"), uid);
            rsvpParams.insert(QStringLiteral("summary"), summary);
            rsvpParams.insert(QStringLiteral("organizer"), organizer);
            rsvpParams.insert(QStringLiteral("status"), m_pendingRsvpStatus);
            m_client->sendRequest(QStringLiteral("calendar.rsvp"), rsvpParams);
        }
        if (m_lastEndTs > m_lastStartTs) {
            loadEvents(m_lastStartTs, m_lastEndTs);
        }
    }
}

void CalendarController::onNotification(const QString &method, const QJsonObject &params)
{
    if (method == QStringLiteral("calendar.reminder")) {
        Q_EMIT eventReminder(
            params.value(QStringLiteral("event_id")).toInteger(),
            params.value(QStringLiteral("title")).toString(),
            params.value(QStringLiteral("start_ts")).toInteger());
    } else if (method == QStringLiteral("calendar.updated")) {
        refreshCalendars();
        if (m_lastEndTs > m_lastStartTs) {
            loadEvents(m_lastStartTs, m_lastEndTs);
        }
    } else if (method == QStringLiteral("oauth.completed")) {
        const QString sid = params.value(QStringLiteral("session_id")).toString();
        if (m_oauthSessionId.isEmpty() || sid != m_oauthSessionId) {
            return;
        }
        m_oauthSessionId.clear();
        if (!params.value(QStringLiteral("success")).toBool()) {
            Q_EMIT calendarError(params.value(QStringLiteral("error")).toString());
            return;
        }
        m_syncing = true;
        Q_EMIT syncingChanged();
        QJsonObject req;
        req.insert(QStringLiteral("email"), m_oauthEmail);
        req.insert(QStringLiteral("access_token"), params.value(QStringLiteral("access_token")).toString());
        req.insert(QStringLiteral("refresh_token"), params.value(QStringLiteral("refresh_token")).toString());
        req.insert(QStringLiteral("expires_at"), params.value(QStringLiteral("expires_at")).toInteger());
        m_connectGoogleReqId = m_client->sendRequest(QStringLiteral("calendar.connect_google"), req);
    }
}
