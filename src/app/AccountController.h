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

public:
    explicit AccountController(DaemonClient *client, QObject *parent = nullptr);

    bool busy() const { return m_busy; }
    QString errorMessage() const { return m_errorMessage; }
    int accountCount() const { return m_accounts.size(); }
    bool accountsLoaded() const { return m_accountsLoaded; }
    QVariantList accounts() const;

    Q_INVOKABLE void refreshAccounts();
    Q_INVOKABLE void lookupAutoconfig(const QString &email);
    Q_INVOKABLE void startOAuth(const QString &provider, const QString &email);
    Q_INVOKABLE void testAndAddAccount(const QJsonObject &params);
    Q_INVOKABLE void updateAccount(qint64 accountId,
                                   const QString &displayName,
                                   int syncIntervalSecs,
                                   const QString &signature,
                                   bool enabled,
                                   const QString &downloadPolicy = QStringLiteral("bodies"));
    Q_INVOKABLE void clearAccountCache(qint64 accountId);
    Q_INVOKABLE void removeAccount(qint64 accountId);

Q_SIGNALS:
    void busyChanged();
    void errorMessageChanged();
    void accountsChanged();
    void autoconfigCompleted(bool found, const QJsonObject &config);
    void oauthUrlReady(const QString &authUrl);
    void oauthCompleted(bool success, const QString &accessToken, const QString &refreshToken, qint64 expiresAt, const QString &error);
    void accountAdded(const QJsonObject &account);
    void accountVerifyFailed(const QString &error);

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

    int m_listReqId = -1;
    int m_autoconfigReqId = -1;
    int m_oauthReqId = -1;
    int m_addReqId = -1;
    QString m_oauthSessionId;
};
