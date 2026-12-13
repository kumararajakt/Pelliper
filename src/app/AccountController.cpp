#include "AccountController.h"
#include "../ipc/DaemonClient.h"

AccountController::AccountController(DaemonClient *client, QObject *parent)
    : QObject(parent)
    , m_client(client)
{
    connect(m_client, &DaemonClient::responseReceived, this, &AccountController::onResponse);
    connect(m_client, &DaemonClient::notificationReceived, this, &AccountController::onNotification);
    connect(m_client, &DaemonClient::connectedChanged, this, [this]() {
        if (m_client->isConnected()) {
            refreshAccounts();
            refreshIdentities();
            refreshRules();
            refreshBlockedSenders();
        }
    });
}

void AccountController::setBusy(bool b)
{
    if (m_busy == b) {
        return;
    }
    m_busy = b;
    Q_EMIT busyChanged();
}

void AccountController::setError(const QString &err)
{
    if (m_errorMessage == err) {
        return;
    }
    m_errorMessage = err;
    Q_EMIT errorMessageChanged();
}

void AccountController::refreshAccounts()
{
    m_listReqId = m_client->sendRequest(QStringLiteral("account.list"));
}

QVariantList AccountController::accounts() const
{
    QVariantList out;
    out.reserve(m_accounts.size());
    for (const auto &v : m_accounts) {
        out.append(v.toObject().toVariantMap());
    }
    return out;
}

void AccountController::lookupAutoconfig(const QString &email)
{
    setError({});
    setBusy(true);
    QJsonObject params;
    params.insert(QStringLiteral("email"), email.trimmed());
    m_autoconfigReqId = m_client->sendRequest(QStringLiteral("account.autoconfig"), params);
}

void AccountController::startOAuth(const QString &provider, const QString &email)
{
    setError({});
    QJsonObject params;
    params.insert(QStringLiteral("provider"), provider.isEmpty() ? QStringLiteral("google") : provider);
    params.insert(QStringLiteral("email"), email.trimmed());
    m_oauthReqId = m_client->sendRequest(QStringLiteral("account.oauth_start"), params);
}

void AccountController::testAndAddAccount(const QJsonObject &params)
{
    setError({});
    setBusy(true);
    m_addReqId = m_client->sendRequest(QStringLiteral("account.test_and_add"), params);
}

void AccountController::updateAccount(qint64 accountId,
                                      const QString &displayName,
                                      int syncIntervalSecs,
                                      const QString &signature,
                                      bool enabled,
                                      const QString &downloadPolicy,
                                      const QString &customTlsPem,
                                      const QString &delegatedUser,
                                      const QString &autoCc,
                                      const QString &autoBcc,
                                      bool requestReadReceipt)
{
    QJsonObject params;
    params.insert(QStringLiteral("account_id"), accountId);
    params.insert(QStringLiteral("display_name"), displayName);
    params.insert(QStringLiteral("sync_interval_secs"), syncIntervalSecs);
    params.insert(QStringLiteral("signature"), signature);
    if (!downloadPolicy.isEmpty()) {
        params.insert(QStringLiteral("download_policy"), downloadPolicy);
    }
    params.insert(QStringLiteral("custom_tls_pem"), customTlsPem);
    params.insert(QStringLiteral("delegated_user"), delegatedUser);
    params.insert(QStringLiteral("auto_cc"), autoCc);
    params.insert(QStringLiteral("auto_bcc"), autoBcc);
    params.insert(QStringLiteral("request_read_receipt"), requestReadReceipt);
    params.insert(QStringLiteral("enabled"), enabled);
    m_client->sendRequest(QStringLiteral("account.update"), params);
    refreshAccounts();
}

void AccountController::refreshIdentities(qint64 accountId)
{
    QJsonObject params;
    if (accountId > 0) {
        params.insert(QStringLiteral("account_id"), accountId);
    }
    m_identitiesReqId = m_client->sendRequest(QStringLiteral("identity.list"), params);
}

void AccountController::addIdentity(qint64 accountId, const QString &email, const QString &displayName, const QString &replyTo, const QString &signature, bool isDefault)
{
    QJsonObject params;
    params.insert(QStringLiteral("account_id"), accountId);
    params.insert(QStringLiteral("email"), email.trimmed());
    params.insert(QStringLiteral("display_name"), displayName.trimmed());
    params.insert(QStringLiteral("reply_to"), replyTo.trimmed());
    params.insert(QStringLiteral("signature"), signature);
    params.insert(QStringLiteral("is_default"), isDefault);
    m_client->sendRequest(QStringLiteral("identity.add"), params);
    refreshIdentities();
}

void AccountController::deleteIdentity(qint64 identityId)
{
    QJsonObject params;
    params.insert(QStringLiteral("id"), identityId);
    m_client->sendRequest(QStringLiteral("identity.delete"), params);
    refreshIdentities();
}

void AccountController::refreshRules(qint64 accountId)
{
    QJsonObject params;
    if (accountId > 0) {
        params.insert(QStringLiteral("account_id"), accountId);
    }
    m_rulesReqId = m_client->sendRequest(QStringLiteral("rule.list"), params);
}

void AccountController::addRule(qint64 accountId, const QString &name, const QString &matchMode, const QString &conditionsJson, const QString &actionsJson, bool stopProcessing)
{
    QJsonObject params;
    if (accountId > 0) {
        params.insert(QStringLiteral("account_id"), accountId);
    }
    params.insert(QStringLiteral("name"), name.trimmed());
    params.insert(QStringLiteral("match_mode"), matchMode);
    params.insert(QStringLiteral("conditions_json"), conditionsJson);
    params.insert(QStringLiteral("actions_json"), actionsJson);
    params.insert(QStringLiteral("stop_processing"), stopProcessing);
    m_client->sendRequest(QStringLiteral("rule.add"), params);
    refreshRules();
}

void AccountController::deleteRule(qint64 ruleId)
{
    QJsonObject params;
    params.insert(QStringLiteral("id"), ruleId);
    m_client->sendRequest(QStringLiteral("rule.delete"), params);
    refreshRules();
}

void AccountController::importSieve(qint64 accountId, const QString &script)
{
    QJsonObject params;
    if (accountId > 0) {
        params.insert(QStringLiteral("account_id"), accountId);
    }
    params.insert(QStringLiteral("script"), script);
    m_client->sendRequest(QStringLiteral("rule.import_sieve"), params);
    refreshRules();
}

void AccountController::refreshBlockedSenders(qint64 accountId)
{
    QJsonObject params;
    if (accountId > 0) {
        params.insert(QStringLiteral("account_id"), accountId);
    }
    m_blockedReqId = m_client->sendRequest(QStringLiteral("sender.list_blocked"), params);
}

void AccountController::blockSender(qint64 accountId, const QString &emailOrDomain)
{
    QJsonObject params;
    if (accountId > 0) {
        params.insert(QStringLiteral("account_id"), accountId);
    }
    params.insert(QStringLiteral("email"), emailOrDomain.trimmed());
    m_client->sendRequest(QStringLiteral("sender.block"), params);
    refreshBlockedSenders();
}

void AccountController::unblockSender(qint64 blockId)
{
    QJsonObject params;
    params.insert(QStringLiteral("id"), blockId);
    m_client->sendRequest(QStringLiteral("sender.unblock"), params);
    refreshBlockedSenders();
}

void AccountController::clearAccountCache(qint64 accountId)
{
    QJsonObject params;
    params.insert(QStringLiteral("account_id"), accountId);
    m_client->sendRequest(QStringLiteral("account.clear_cache"), params);
}

void AccountController::removeAccount(qint64 accountId)
{
    QJsonObject params;
    params.insert(QStringLiteral("account_id"), accountId);
    m_client->sendRequest(QStringLiteral("account.remove"), params);
    refreshAccounts();
}

void AccountController::loadAutoReply(qint64 accountId)
{
    QJsonObject params;
    params.insert(QStringLiteral("account_id"), accountId);
    m_autoReplyReqId = m_client->sendRequest(QStringLiteral("account.get_auto_reply"), params);
}

void AccountController::saveAutoReply(qint64 accountId,
                                      bool enabled,
                                      const QString &subject,
                                      const QString &body,
                                      qint64 startTs,
                                      qint64 endTs,
                                      int intervalDays)
{
    QJsonObject params;
    params.insert(QStringLiteral("account_id"), accountId);
    params.insert(QStringLiteral("enabled"), enabled);
    params.insert(QStringLiteral("subject"), subject);
    params.insert(QStringLiteral("body"), body);
    params.insert(QStringLiteral("start_ts"), startTs);
    params.insert(QStringLiteral("end_ts"), endTs);
    params.insert(QStringLiteral("interval_days"), intervalDays);
    m_autoReplyReqId = m_client->sendRequest(QStringLiteral("account.set_auto_reply"), params);
}

void AccountController::onResponse(int id, const QJsonObject &result, const QJsonObject &error)
{
    if (id == m_listReqId) {
        m_listReqId = -1;
        m_accountsLoaded = true;
        if (error.isEmpty()) {
            m_accounts = result.value(QStringLiteral("accounts")).toArray();
        }
        Q_EMIT accountsChanged();
        return;
    }

    if (id == m_autoconfigReqId) {
        m_autoconfigReqId = -1;
        setBusy(false);
        const bool found = error.isEmpty() && result.value(QStringLiteral("found")).toBool();
        Q_EMIT autoconfigCompleted(found, result.value(QStringLiteral("config")).toObject());
        return;
    }

    if (id == m_oauthReqId) {
        m_oauthReqId = -1;
        if (error.isEmpty()) {
            m_oauthSessionId = result.value(QStringLiteral("session_id")).toString();
            Q_EMIT oauthUrlReady(result.value(QStringLiteral("auth_url")).toString());
        } else {
            setError(error.value(QStringLiteral("message")).toString());
        }
        return;
    }

    if (id == m_addReqId) {
        m_addReqId = -1;
        setBusy(false);
        if (!error.isEmpty()) {
            const QString msg = error.value(QStringLiteral("message")).toString(QStringLiteral("Connection failed"));
            setError(msg);
            Q_EMIT accountVerifyFailed(msg);
        } else {
            refreshAccounts();
            Q_EMIT accountAdded(result.value(QStringLiteral("account")).toObject());
        }
        return;
    }

    if (id == m_identitiesReqId) {
        m_identitiesReqId = -1;
        if (error.isEmpty()) {
            QVariantList out;
            const auto arr = result.value(QStringLiteral("identities")).toArray();
            for (const auto &v : arr) {
                out.append(v.toObject().toVariantMap());
            }
            m_identities = out;
            Q_EMIT identitiesChanged();
        }
        return;
    }

    if (id == m_rulesReqId) {
        m_rulesReqId = -1;
        if (error.isEmpty()) {
            QVariantList out;
            const auto arr = result.value(QStringLiteral("rules")).toArray();
            for (const auto &v : arr) {
                out.append(v.toObject().toVariantMap());
            }
            m_rules = out;
            Q_EMIT rulesChanged();
        }
        return;
    }

    if (id == m_blockedReqId) {
        m_blockedReqId = -1;
        if (error.isEmpty()) {
            QVariantList out;
            const auto arr = result.value(QStringLiteral("blocked")).toArray();
            for (const auto &v : arr) {
                out.append(v.toObject().toVariantMap());
            }
            m_blockedSenders = out;
            Q_EMIT blockedSendersChanged();
        }
        return;
    }

    if (id == m_autoReplyReqId) {
        m_autoReplyReqId = -1;
        if (error.isEmpty()) {
            const QVariantMap cfg = result.value(QStringLiteral("auto_reply")).toObject().toVariantMap();
            const qint64 accId = cfg.value(QStringLiteral("account_id")).toLongLong();
            Q_EMIT autoReplyLoaded(accId, cfg);
        }
    }
}

void AccountController::onNotification(const QString &method, const QJsonObject &params)
{
    if (method != QStringLiteral("oauth.completed")) {
        return;
    }
    if (!m_oauthSessionId.isEmpty() && params.value(QStringLiteral("session_id")).toString() != m_oauthSessionId) {
        return;
    }
    m_oauthSessionId.clear();
    const bool ok = params.value(QStringLiteral("success")).toBool();
    Q_EMIT oauthCompleted(
        ok,
        params.value(QStringLiteral("access_token")).toString(),
        params.value(QStringLiteral("refresh_token")).toString(),
        params.value(QStringLiteral("expires_at")).toInteger(),
        params.value(QStringLiteral("error")).toString());
}
