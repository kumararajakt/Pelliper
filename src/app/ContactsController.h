#pragma once

#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <QString>
#include <QVariantList>

class DaemonClient;

class ContactsController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList addressBooks READ addressBooks NOTIFY addressBooksChanged)
    Q_PROPERTY(QVariantList contacts READ contacts NOTIFY contactsChanged)
    Q_PROPERTY(bool syncing READ syncing NOTIFY syncingChanged)

public:
    explicit ContactsController(DaemonClient *client, QObject *parent = nullptr);

    QVariantList addressBooks() const { return m_addressBooks; }
    QVariantList contacts() const { return m_contacts; }
    bool syncing() const { return m_syncing; }

    Q_INVOKABLE void refreshBooks();
    Q_INVOKABLE void createBook(const QString &name,
                                  const QString &carddavUrl,
                                  const QString &username,
                                  const QString &password);
    Q_INVOKABLE void deleteBook(qint64 bookId);
    Q_INVOKABLE void syncBook(qint64 bookId);
    Q_INVOKABLE void syncAllBooks();
    Q_INVOKABLE void startGoogleOAuth(const QString &email);
    Q_INVOKABLE void loadContacts(qint64 bookId = 0, const QString &query = QString());
    Q_INVOKABLE void upsertContact(qint64 bookId,
                                     const QString &uid,
                                     const QString &displayName,
                                     const QString &email,
                                     const QString &phone,
                                     const QString &organization,
                                     const QString &notes);
    Q_INVOKABLE void deleteContact(qint64 contactId);
    Q_INVOKABLE void importVcf(qint64 bookId, const QString &vcfText);

Q_SIGNALS:
    void addressBooksChanged();
    void contactsChanged();
    void syncingChanged();
    void contactsError(const QString &error);
    void googleOAuthUrlReady(const QString &authUrl);
    void googleContactsConnected(int synced);

private Q_SLOTS:
    void onResponse(int id, const QJsonObject &result, const QJsonObject &error);
    void onNotification(const QString &method, const QJsonObject &params);

private:
    DaemonClient *m_client = nullptr;
    QVariantList m_addressBooks;
    QVariantList m_contacts;
    bool m_syncing = false;
    qint64 m_lastBookId = 0;
    QString m_lastQuery;

    int m_listBooksReqId = -1;
    int m_listContactsReqId = -1;
    QSet<int> m_syncReqIds;
    int m_upsertReqId = -1;
    int m_importReqId = -1;
    int m_oauthReqId = -1;
    int m_connectGoogleReqId = -1;
    QString m_oauthSessionId;
    QString m_oauthEmail;
};
