#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>

class DaemonClient;

class MessageController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qint64 messageId READ messageId NOTIFY messageChanged)
    Q_PROPERTY(qint64 accountId READ accountId NOTIFY messageChanged)
    Q_PROPERTY(QString subject READ subject NOTIFY messageChanged)
    Q_PROPERTY(QString senderName READ senderName NOTIFY messageChanged)
    Q_PROPERTY(QString senderAddress READ senderAddress NOTIFY messageChanged)
    Q_PROPERTY(QString toText READ toText NOTIFY messageChanged)
    Q_PROPERTY(QString ccText READ ccText NOTIFY messageChanged)
    Q_PROPERTY(QString bccText READ bccText NOTIFY messageChanged)
    Q_PROPERTY(QString dateText READ dateText NOTIFY messageChanged)
    Q_PROPERTY(QString textPlain READ textPlain NOTIFY messageChanged)
    Q_PROPERTY(QString textHtml READ textHtml NOTIFY messageChanged)
    Q_PROPERTY(bool bodySynced READ bodySynced NOTIFY messageChanged)
    Q_PROPERTY(bool unread READ unread NOTIFY messageChanged)
    Q_PROPERTY(bool starred READ starred NOTIFY messageChanged)
    Q_PROPERTY(QString dispositionNotificationTo READ dispositionNotificationTo NOTIFY messageChanged)
    Q_PROPERTY(bool readReceiptSent READ readReceiptSent NOTIFY messageChanged)
    Q_PROPERTY(QString listUnsubscribe READ listUnsubscribe NOTIFY messageChanged)
    Q_PROPERTY(bool listUnsubscribePost READ listUnsubscribePost NOTIFY messageChanged)
    Q_PROPERTY(qint64 snoozedUntil READ snoozedUntil NOTIFY messageChanged)
    Q_PROPERTY(qint64 replyReminderAt READ replyReminderAt NOTIFY messageChanged)
    Q_PROPERTY(QString otpCode READ otpCode NOTIFY messageChanged)
    Q_PROPERTY(QString dkimStatus READ dkimStatus NOTIFY messageChanged)
    Q_PROPERTY(QString dmarcStatus READ dmarcStatus NOTIFY messageChanged)
    Q_PROPERTY(QString spfStatus READ spfStatus NOTIFY messageChanged)
    Q_PROPERTY(bool bimiVerified READ bimiVerified NOTIFY messageChanged)
    Q_PROPERTY(QVariantList attachments READ attachments NOTIFY messageChanged)
    Q_PROPERTY(QVariantList threadMessages READ threadMessages NOTIFY messageChanged)
    Q_PROPERTY(QVariantList contactSuggestions READ contactSuggestions NOTIFY contactSuggestionsChanged)

public:
    explicit MessageController(DaemonClient *client, QObject *parent = nullptr);

    qint64 messageId() const { return m_messageId; }
    qint64 accountId() const { return m_accountId; }
    QString subject() const { return m_subject; }
    QString senderName() const { return m_senderName; }
    QString senderAddress() const { return m_senderAddress; }
    QString toText() const { return m_toText; }
    QString ccText() const { return m_ccText; }
    QString bccText() const { return m_bccText; }
    QString dateText() const { return m_dateText; }
    QString textPlain() const { return m_textPlain; }
    QString textHtml() const { return m_textHtml; }
    bool bodySynced() const { return m_bodySynced; }
    bool unread() const { return m_unread; }
    bool starred() const { return m_starred; }
    QString dispositionNotificationTo() const { return m_dispositionNotificationTo; }
    bool readReceiptSent() const { return m_readReceiptSent; }
    QString listUnsubscribe() const { return m_listUnsubscribe; }
    bool listUnsubscribePost() const { return m_listUnsubscribePost; }
    qint64 snoozedUntil() const { return m_snoozedUntil; }
    qint64 replyReminderAt() const { return m_replyReminderAt; }
    QString otpCode() const { return m_otpCode; }
    QString dkimStatus() const { return m_dkimStatus; }
    QString dmarcStatus() const { return m_dmarcStatus; }
    QString spfStatus() const { return m_spfStatus; }
    bool bimiVerified() const { return m_bimiVerified; }
    QVariantList attachments() const { return m_attachments; }
    QVariantList threadMessages() const { return m_threadMessages; }
    QVariantList contactSuggestions() const { return m_contactSuggestions; }

    Q_INVOKABLE void openMessage(qint64 accountId, qint64 messageId);
    void setClockFormat(const QString &clockFormat);
    Q_INVOKABLE void toggleRead(qint64 messageId, bool markRead);
    Q_INVOKABLE void toggleStar(qint64 messageId, bool star);
    Q_INVOKABLE void archiveMessage(qint64 messageId);
    Q_INVOKABLE void deleteMessage(qint64 messageId);
    Q_INVOKABLE void sendMessage(qint64 accountId,
                                 const QString &to,
                                 const QString &cc,
                                 const QString &bcc,
                                 const QString &subject,
                                 const QString &body,
                                 const QVariantList &attachments,
                                 qint64 identityId = 0,
                                 qint64 sendAfter = 0,
                                 bool requestReadReceipt = false,
                                 bool pgpSign = false,
                                 bool pgpEncrypt = false);
    Q_INVOKABLE void snoozeMessage(qint64 messageId, qint64 untilTs);
    Q_INVOKABLE void setReplyReminder(qint64 messageId, qint64 remindAt);
    Q_INVOKABLE void sendReadReceipt(qint64 messageId, bool send = true);
    Q_INVOKABLE void unsubscribeMessage(qint64 messageId);
    Q_INVOKABLE void moveMessage(qint64 messageId, qint64 targetFolderId);
    Q_INVOKABLE void deleteMessagePermanently(qint64 messageId);
    Q_INVOKABLE void decryptPgpMessage(qint64 messageId);
    Q_INVOKABLE void prepareAttachmentPreview(qint64 attachmentId);
    Q_INVOKABLE void copyToClipboard(const QString &text);
    Q_INVOKABLE void openInBrowser();
    Q_INVOKABLE void openAttachment(qint64 attachmentId);
    Q_INVOKABLE void saveAttachmentAs(qint64 attachmentId, const QUrl &destFileUrl);
    Q_INVOKABLE void saveAllAttachments(const QUrl &destDirUrl);
    static QString sanitizeAttachmentFilename(const QString &rawName);
    Q_INVOKABLE void saveDraft(qint64 draftId,
                               qint64 accountId,
                               const QString &to,
                               const QString &cc,
                               const QString &bcc,
                               const QString &subject,
                               const QString &body);
    Q_INVOKABLE void discardDraft(qint64 draftId);
    Q_INVOKABLE void fetchRawSource(qint64 messageId);
    Q_INVOKABLE void saveEml(const QUrl &destFileUrl, const QString &rawText);
    Q_INVOKABLE void exportPdf(const QUrl &destFileUrl);
    Q_INVOKABLE void suggestContacts(const QString &query);

Q_SIGNALS:
    void messageChanged();
    void messageRemoved(qint64 messageId);
    void outboxStatus(const QString &status, const QString &error);
    void attachmentSaved(const QString &path);
    void attachmentError(const QString &error);
    void draftSaved(qint64 draftId);
    void rawSourceReady(const QString &rawText);
    void contactSuggestionsChanged();
    void unsubscribeCompleted(bool unsubscribed, const QString &method, const QString &targetOrUrl, const QString &error);
    void reminderTriggered(qint64 messageId, const QString &subject, const QString &kind);
    void pgpDecrypted(bool verified, const QString &plaintext, const QString &details, const QString &error);
    void attachmentPreviewReady(qint64 attachmentId, const QString &filename, const QString &mimeType, const QString &localPath);

private Q_SLOTS:
    void onResponse(int id, const QJsonObject &result, const QJsonObject &error);
    void onNotification(const QString &method, const QJsonObject &params);

private:
    static QString formatAddressList(const QString &jsonStr);
    static void extractFirstAddress(const QString &jsonStr, QString &nameOut, QString &addrOut);
    QString formatFullDate(qint64 epochSecs) const;
    QString formatShortDate(qint64 epochSecs) const;
    QString resolveInlineCids(const QString &html) const;

    DaemonClient *m_client = nullptr;
    bool m_use24Hour = false;
    qint64 m_dateTs = 0;
    int m_getReqId = -1;
    int m_draftSaveReqId = -1;
    int m_rawReqId = -1;
    int m_contactsReqId = -1;
    int m_unsubReqId = -1;
    int m_pgpReqId = -1;
    QHash<int, qint64> m_pendingPreviewIds; // reqId -> attachmentId
    QHash<int, QString> m_pendingAttAction; // reqId -> "open" | destFilePath
    QHash<int, QString> m_pendingInlineAtts; // reqId -> content_id
    QHash<QString, QString> m_inlineCidPaths; // content_id -> local_path
    QVariantList m_contactSuggestions;

    qint64 m_messageId = 0;
    qint64 m_accountId = 0;
    QString m_subject;
    QString m_senderName;
    QString m_senderAddress;
    QString m_toText;
    QString m_ccText;
    QString m_bccText;
    QString m_dateText;
    QString m_textPlain;
    QString m_rawTextHtml;
    QString m_textHtml;
    bool m_bodySynced = false;
    bool m_unread = false;
    bool m_starred = false;
    QString m_dispositionNotificationTo;
    bool m_readReceiptSent = false;
    QString m_listUnsubscribe;
    bool m_listUnsubscribePost = false;
    qint64 m_snoozedUntil = 0;
    qint64 m_replyReminderAt = 0;
    QString m_otpCode;
    QString m_dkimStatus;
    QString m_dmarcStatus;
    QString m_spfStatus;
    bool m_bimiVerified = false;
    QVariantList m_attachments;
    QVariantList m_threadMessages;
};
