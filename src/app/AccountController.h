#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QVariantList>

class DaemonClient;

class AccountController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(int accountCount READ accountCount NOTIFY accountsChanged)
    Q_PROPERTY(bool accountsLoaded READ accountsLoaded NOTIFY accountsChanged)
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY accountsChanged)
    Q_PROPERTY(QVariantList identities READ identities NOTIFY identitiesChanged)
    Q_PROPERTY(QVariantList rules READ rules NOTIFY rulesChanged)
    Q_PROPERTY(QVariantList blockedSenders READ blockedSenders NOTIFY blockedSendersChanged)

public:
    explicit AccountController(DaemonClient *client, QObject *parent = nullptr);

    bool busy() const { return m_busy; }
    QString errorMessage() const { return m_errorMessage; }
    int accountCount() const { return m_accounts.size(); }
    bool accountsLoaded() const { return m_accountsLoaded; }
    QVariantList accounts() const;
    QVariantList identities() const { return m_identities; }
    QVariantList rules() const { return m_rules; }
    QVariantList blockedSenders() const { return m_blockedSenders; }

    Q_INVOKABLE void refreshAccounts();
    Q_INVOKABLE void lookupAutoconfig(const QString &email);
    Q_INVOKABLE void startOAuth(const QString &provider, const QString &email);
    Q_INVOKABLE void testAndAddAccount(const QJsonObject &params);
    Q_INVOKABLE void updateAccount(qint64 accountId,
                                   const QString &displayName,
                                   int syncIntervalSecs,
                                   const QString &signature,
                                   bool enabled,
                                   const QString &downloadPolicy = QStringLiteral("bodies"),
                                   const QString &customTlsPem = QString(),
                                   const QString &delegatedUser = QString(),
                                   const QString &autoCc = QString(),
                                   const QString &autoBcc = QString(),
                                   bool requestReadReceipt = false);
    Q_INVOKABLE void clearAccountCache(qint64 accountId);
    Q_INVOKABLE void removeAccount(qint64 accountId);
    Q_INVOKABLE void loadAutoReply(qint64 accountId);
    Q_INVOKABLE void saveAutoReply(qint64 accountId,
                                   bool enabled,
                                   const QString &subject,
                                   const QString &body,
                                   qint64 startTs = 0,
                                   qint64 endTs = 0,
                                   int intervalDays = 7);

    Q_INVOKABLE void refreshIdentities(qint64 accountId = 0);
    Q_INVOKABLE void addIdentity(qint64 accountId, const QString &email, const QString &displayName, const QString &replyTo, const QString &signature, bool isDefault);
    Q_INVOKABLE void deleteIdentity(qint64 identityId);

    Q_INVOKABLE void refreshRules(qint64 accountId = 0);
    Q_INVOKABLE void addRule(qint64 accountId, const QString &name, const QString &matchMode, const QString &conditionsJson, const QString &actionsJson, bool stopProcessing);
    Q_INVOKABLE void deleteRule(qint64 ruleId);
    Q_INVOKABLE void importSieve(qint64 accountId, const QString &script);

    Q_INVOKABLE void refreshBlockedSenders(qint64 accountId = 0);
    Q_INVOKABLE void blockSender(qint64 accountId, const QString &emailOrDomain);
    Q_INVOKABLE void unblockSender(qint64 blockId);

Q_SIGNALS:
    void busyChanged();
    void errorMessageChanged();
    void accountsChanged();
    void identitiesChanged();
    void rulesChanged();
    void blockedSendersChanged();
    void autoconfigCompleted(bool found, const QJsonObject &config);
    void oauthUrlReady(const QString &authUrl);
    void oauthCompleted(bool success, const QString &accessToken, const QString &refreshToken, qint64 expiresAt, const QString &error);
    void accountAdded(const QJsonObject &account);
    void accountVerifyFailed(const QString &error);
    void autoReplyLoaded(qint64 accountId, const QVariantMap &config);

private Q_SLOTS:
    void onResponse(int id, const QJsonObject &result, const QJsonObject &error);
    void onNotification(const QString &method, const QJsonObject &params);

private:
    void setBusy(bool b);
    void setError(const QString &err);

    DaemonClient *m_client = nullptr;
    bool m_busy = false;
    bool m_accountsLoaded = false;
    QString m_errorMessage;
    QJsonArray m_accounts;
    QVariantList m_identities;
    QVariantList m_rules;
    QVariantList m_blockedSenders;

    int m_listReqId = -1;
    int m_autoconfigReqId = -1;
    int m_oauthReqId = -1;
    int m_addReqId = -1;
    int m_identitiesReqId = -1;
    int m_rulesReqId = -1;
    int m_blockedReqId = -1;
    int m_autoReplyReqId = -1;
    QString m_oauthSessionId;
};
