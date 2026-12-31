#include "ContactsController.h"
#include "../ipc/DaemonClient.h"

#include <QDesktopServices>
#include <QJsonArray>
#include <QUrl>

ContactsController::ContactsController(DaemonClient *client, QObject *parent)
    : QObject(parent)
    , m_client(client)
{
    connect(m_client, &DaemonClient::responseReceived, this, &ContactsController::onResponse);
    connect(m_client, &DaemonClient::notificationReceived, this, &ContactsController::onNotification);
    connect(m_client, &DaemonClient::connectedChanged, this, [this]() {
        if (m_client->isConnected()) {
            refreshBooks();
            loadContacts(m_lastBookId, m_lastQuery);
        } else {
            m_syncReqIds.clear();
            if (m_syncing) {
                m_syncing = false;
                Q_EMIT syncingChanged();
            }
        }
    });
}

void ContactsController::refreshBooks()
{
    m_listBooksReqId = m_client->sendRequest(QStringLiteral("contacts.list_books"));
}

void ContactsController::createBook(const QString &name,
                                    const QString &carddavUrl,
                                    const QString &username,
                                    const QString &password)
{
    QJsonObject params;
    params.insert(QStringLiteral("name"), name.trimmed());
    params.insert(QStringLiteral("carddav_url"), carddavUrl.trimmed());
    params.insert(QStringLiteral("username"), username.trimmed());
    params.insert(QStringLiteral("password"), password);
    m_client->sendRequest(QStringLiteral("contacts.create_book"), params);
    refreshBooks();
}

void ContactsController::deleteBook(qint64 bookId)
{
    QJsonObject params;
    params.insert(QStringLiteral("id"), bookId);
    m_client->sendRequest(QStringLiteral("contacts.delete_book"), params);
    if (m_lastBookId == bookId) {
        m_lastBookId = 0;
    }
    refreshBooks();
    loadContacts(m_lastBookId, m_lastQuery);
}

void ContactsController::syncBook(qint64 bookId)
{
    QJsonObject params;
    params.insert(QStringLiteral("id"), bookId);
    const int reqId = m_client->sendRequest(QStringLiteral("contacts.sync_book"), params);
    if (reqId > 0) {
        m_syncReqIds.insert(reqId);
        if (!m_syncing) {
            m_syncing = true;
            Q_EMIT syncingChanged();
        }
    }
}

void ContactsController::syncAllBooks()
{
    for (const auto &v : m_addressBooks) {
        const QVariantMap m = v.toMap();
        if (!m.value(QStringLiteral("is_local")).toBool()) {
            syncBook(m.value(QStringLiteral("id")).toLongLong());
        }
    }
}

void ContactsController::startGoogleOAuth(const QString &email)
{
    m_oauthEmail = email.trimmed();
    QJsonObject params;
    params.insert(QStringLiteral("email"), m_oauthEmail);
    m_oauthReqId = m_client->sendRequest(QStringLiteral("contacts.oauth_start"), params);
}

void ContactsController::loadContacts(qint64 bookId, const QString &query)
{
    m_lastBookId = bookId;
    m_lastQuery = query;
    QJsonObject params;
    if (bookId > 0) {
        params.insert(QStringLiteral("address_book_id"), bookId);
    }
    if (!query.trimmed().isEmpty()) {
        params.insert(QStringLiteral("query"), query.trimmed());
    }
    m_listContactsReqId = m_client->sendRequest(QStringLiteral("contacts.list"), params);
}

void ContactsController::upsertContact(qint64 bookId,
                                       const QString &uid,
                                       const QString &displayName,
                                       const QString &email,
                                       const QString &phone,
                                       const QString &organization,
                                       const QString &notes)
{
    QJsonObject params;
    if (bookId > 0) {
        params.insert(QStringLiteral("address_book_id"), bookId);
    }
    if (!uid.trimmed().isEmpty()) {
        params.insert(QStringLiteral("uid"), uid.trimmed());
    }
    params.insert(QStringLiteral("display_name"), displayName.trimmed());
    params.insert(QStringLiteral("email"), email.trimmed());
    params.insert(QStringLiteral("phone"), phone.trimmed());
    params.insert(QStringLiteral("organization"), organization.trimmed());
    params.insert(QStringLiteral("notes"), notes);
    m_upsertReqId = m_client->sendRequest(QStringLiteral("contacts.upsert"), params);
}

void ContactsController::deleteContact(qint64 contactId)
{
    QJsonObject params;
    params.insert(QStringLiteral("id"), contactId);
    m_client->sendRequest(QStringLiteral("contacts.delete"), params);
    loadContacts(m_lastBookId, m_lastQuery);
}

void ContactsController::importVcf(qint64 bookId, const QString &vcfText)
{
    QJsonObject params;
    if (bookId > 0) {
        params.insert(QStringLiteral("address_book_id"), bookId);
    }
    params.insert(QStringLiteral("vcf"), vcfText);
    m_importReqId = m_client->sendRequest(QStringLiteral("contacts.import_vcf"), params);
}

void ContactsController::onResponse(int id, const QJsonObject &result, const QJsonObject &error)
{
    if (id == m_listBooksReqId) {
        m_listBooksReqId = -1;
        if (error.isEmpty()) {
            QVariantList out;
            const auto arr = result.value(QStringLiteral("address_books")).toArray();
            for (const auto &v : arr) {
                out.append(v.toObject().toVariantMap());
            }
            m_addressBooks = out;
            Q_EMIT addressBooksChanged();
        }
        return;
    }

    if (id == m_listContactsReqId) {
        m_listContactsReqId = -1;
        if (error.isEmpty()) {
            QVariantList out;
            const auto arr = result.value(QStringLiteral("contacts")).toArray();
            for (const auto &v : arr) {
                out.append(v.toObject().toVariantMap());
            }
            m_contacts = out;
            Q_EMIT contactsChanged();
        }
        return;
    }

    if (m_syncReqIds.remove(id)) {
        if (m_syncReqIds.isEmpty() && m_syncing) {
            m_syncing = false;
            Q_EMIT syncingChanged();
        }
        if (!error.isEmpty()) {
            Q_EMIT contactsError(error.value(QStringLiteral("message")).toString());
        } else {
            loadContacts(m_lastBookId, m_lastQuery);
        }
        return;
    }

    if (id == m_upsertReqId || id == m_importReqId) {
        if (id == m_upsertReqId) {
            m_upsertReqId = -1;
        } else {
            m_importReqId = -1;
        }
        if (!error.isEmpty()) {
            Q_EMIT contactsError(error.value(QStringLiteral("message")).toString());
        } else {
            refreshBooks();
            loadContacts(m_lastBookId, m_lastQuery);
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
            Q_EMIT contactsError(error.value(QStringLiteral("message")).toString());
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
            Q_EMIT contactsError(error.value(QStringLiteral("message")).toString());
        } else {
            refreshBooks();
            loadContacts(m_lastBookId, m_lastQuery);
            Q_EMIT googleContactsConnected(result.value(QStringLiteral("synced")).toInt());
        }
        return;
    }
}

void ContactsController::onNotification(const QString &method, const QJsonObject &params)
{
    if (method == QStringLiteral("contacts.updated")) {
        refreshBooks();
        loadContacts(m_lastBookId, m_lastQuery);
    } else if (method == QStringLiteral("oauth.completed")) {
        const QString sid = params.value(QStringLiteral("session_id")).toString();
        if (m_oauthSessionId.isEmpty() || sid != m_oauthSessionId) {
            return;
        }
        m_oauthSessionId.clear();
        if (!params.value(QStringLiteral("success")).toBool()) {
            Q_EMIT contactsError(params.value(QStringLiteral("error")).toString());
            return;
        }
        m_syncing = true;
        Q_EMIT syncingChanged();
        QJsonObject req;
        req.insert(QStringLiteral("email"), m_oauthEmail);
        req.insert(QStringLiteral("access_token"), params.value(QStringLiteral("access_token")).toString());
        req.insert(QStringLiteral("refresh_token"), params.value(QStringLiteral("refresh_token")).toString());
        req.insert(QStringLiteral("expires_at"), params.value(QStringLiteral("expires_at")).toInteger());
        m_connectGoogleReqId = m_client->sendRequest(QStringLiteral("contacts.connect_google"), req);
    }
}
