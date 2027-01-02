#pragma once

#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <QString>
#include <QUrl>
#include <QVariantList>

class DaemonClient;

class CalendarController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList calendars READ calendars NOTIFY calendarsChanged)
    Q_PROPERTY(QVariantList events READ events NOTIFY eventsChanged)
    Q_PROPERTY(bool syncing READ syncing NOTIFY syncingChanged)

public:
    explicit CalendarController(DaemonClient *client, QObject *parent = nullptr);

    QVariantList calendars() const { return m_calendars; }
    QVariantList events() const { return m_events; }
    bool syncing() const { return m_syncing; }

    Q_INVOKABLE void refreshCalendars();
    Q_INVOKABLE void createCalendar(const QString &name,
                                      const QString &color,
                                      const QString &caldavUrl,
                                      const QString &username,
                                      const QString &password);
    Q_INVOKABLE void updateCalendar(qint64 calendarId, const QString &name, const QString &color);
    Q_INVOKABLE void exportCalendar(qint64 calendarId, const QUrl &destUrl);
    Q_INVOKABLE void deleteCalendar(qint64 calendarId);
    Q_INVOKABLE void syncCalendar(qint64 calendarId);
    Q_INVOKABLE void syncAllCalendars();
    Q_INVOKABLE void startGoogleOAuth(const QString &email);
    Q_INVOKABLE void loadEvents(qint64 startTs, qint64 endTs);
    Q_INVOKABLE void createEvent(qint64 calendarId,
                                   const QString &title,
                                   const QString &description,
                                   const QString &location,
                                   qint64 startTs,
                                   qint64 endTs,
                                   bool allDay,
                                   int reminderMins = 15);
    Q_INVOKABLE void deleteEvent(qint64 eventId);
    Q_INVOKABLE void importIcsAndRespond(qint64 accountId, const QString &icsText, const QString &rsvpStatus);

Q_SIGNALS:
    void calendarsChanged();
    void eventsChanged();
    void syncingChanged();
    void eventReminder(qint64 eventId, const QString &title, qint64 startTs);
    void calendarError(const QString &error);
    void googleOAuthUrlReady(const QString &authUrl);
    void googleCalendarConnected(int calendars, int events);
    void calendarExported(const QString &filePath, int eventCount);

private Q_SLOTS:
    void onResponse(int id, const QJsonObject &result, const QJsonObject &error);
    void onNotification(const QString &method, const QJsonObject &params);

private:
    DaemonClient *m_client = nullptr;
    QVariantList m_calendars;
    QVariantList m_events;
    bool m_syncing = false;
    qint64 m_lastStartTs = 0;
    qint64 m_lastEndTs = 0;

    int m_listCalReqId = -1;
    int m_listEventsReqId = -1;
    int m_exportEventsReqId = -1;
    qint64 m_pendingExportCalendarId = 0;
    QString m_pendingExportPath;
    QSet<int> m_syncReqIds;
    int m_importReqId = -1;
    int m_oauthReqId = -1;
    int m_connectGoogleReqId = -1;
    QString m_oauthSessionId;
    QString m_oauthEmail;
    qint64 m_pendingRsvpAccountId = 0;
    QString m_pendingRsvpStatus;
    QString m_pendingRsvpIcs;
};
