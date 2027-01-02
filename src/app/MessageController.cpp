#include "MessageController.h"
#include "../ipc/DaemonClient.h"
#ifdef HAVE_WEBENGINE
#include "../web/CidSchemeHandler.h"
#endif

#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QPdfWriter>
#include <QSet>
#include <QStandardPaths>
#include <QTextDocument>

MessageController::MessageController(DaemonClient *client, QObject *parent)
    : QObject(parent)
    , m_client(client)
{
    connect(m_client, &DaemonClient::responseReceived, this, &MessageController::onResponse);
    connect(m_client, &DaemonClient::notificationReceived, this, &MessageController::onNotification);
}

void MessageController::openMessage(qint64 accountId, qint64 messageId)
{
    m_accountId = accountId;
    m_messageId = messageId;
    m_textPlain.clear();
    m_rawTextHtml.clear();
    m_textHtml.clear();
    m_attachments.clear();
    m_threadMessages.clear();
    m_inlineCidPaths.clear();
    m_pendingInlineAtts.clear();
    m_bodySynced = false;
    Q_EMIT messageChanged();

    QJsonObject params;
    params.insert(QStringLiteral("account_id"), accountId);
    params.insert(QStringLiteral("message_id"), messageId);
    m_getReqId = m_client->sendRequest(QStringLiteral("message.get"), params);
}

void MessageController::setClockFormat(const QString &clockFormat)
{
    const bool use24 = (clockFormat == QStringLiteral("24h"));
    if (m_use24Hour == use24) {
        return;
    }
    m_use24Hour = use24;
    if (m_messageId <= 0) {
        return;
    }
    m_dateText = formatFullDate(m_dateTs);
    for (QVariant &entryVar : m_threadMessages) {
        QVariantMap entry = entryVar.toMap();
        const qint64 mts = entry.value(QStringLiteral("dateTs")).toLongLong();
        entry.insert(QStringLiteral("dateText"), formatShortDate(mts));
        entryVar = entry;
    }
    Q_EMIT messageChanged();
}

QString MessageController::formatFullDate(qint64 epochSecs) const
{
    if (epochSecs <= 0) {
        return {};
    }
    return QDateTime::fromSecsSinceEpoch(epochSecs).toString(
        m_use24Hour ? QStringLiteral("ddd, MMM d, yyyy HH:mm") : QStringLiteral("ddd, MMM d, yyyy h:mm AP"));
}

QString MessageController::formatShortDate(qint64 epochSecs) const
{
    if (epochSecs <= 0) {
        return {};
    }
    return QDateTime::fromSecsSinceEpoch(epochSecs).toString(
        m_use24Hour ? QStringLiteral("MMM d, HH:mm") : QStringLiteral("MMM d, h:mm AP"));
}

void MessageController::toggleRead(qint64 messageId, bool markRead)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    params.insert(QStringLiteral("add_mask"), markRead ? 1 : 0);
    params.insert(QStringLiteral("remove_mask"), markRead ? 0 : 1);
    m_client->sendRequest(QStringLiteral("message.set_flags"), params);

    if (m_messageId == messageId) {
        m_unread = !markRead;
        Q_EMIT messageChanged();
    }
}

void MessageController::toggleStar(qint64 messageId, bool star)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    params.insert(QStringLiteral("add_mask"), star ? 2 : 0);
    params.insert(QStringLiteral("remove_mask"), star ? 0 : 2);
    m_client->sendRequest(QStringLiteral("message.set_flags"), params);

    if (m_messageId == messageId) {
        m_starred = star;
        Q_EMIT messageChanged();
    }
}

void MessageController::archiveMessage(qint64 messageId)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    m_client->sendRequest(QStringLiteral("message.archive"), params);
    if (m_messageId == messageId) {
        m_messageId = 0;
        Q_EMIT messageChanged();
    }
    Q_EMIT messageRemoved(messageId);
}

void MessageController::deleteMessage(qint64 messageId)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    m_client->sendRequest(QStringLiteral("message.delete"), params);
    if (m_messageId == messageId) {
        m_messageId = 0;
        Q_EMIT messageChanged();
    }
    Q_EMIT messageRemoved(messageId);
}

void MessageController::sendMessage(qint64 accountId,
                                    const QString &to,
                                    const QString &cc,
                                    const QString &bcc,
                                    const QString &subject,
                                    const QString &body,
                                    const QVariantList &attachments,
                                    qint64 identityId,
                                    qint64 sendAfter,
                                    bool requestReadReceipt,
                                    bool pgpSign,
                                    bool pgpEncrypt)
{
    QJsonObject params;
    params.insert(QStringLiteral("account_id"), accountId);
    params.insert(QStringLiteral("to"), to);
    params.insert(QStringLiteral("cc"), cc);
    params.insert(QStringLiteral("bcc"), bcc);
    params.insert(QStringLiteral("subject"), subject);
    params.insert(QStringLiteral("body"), body);
    params.insert(QStringLiteral("attachments"), QJsonArray::fromVariantList(attachments));
    if (identityId > 0) {
        params.insert(QStringLiteral("identity_id"), identityId);
    }
    if (sendAfter > 0) {
        params.insert(QStringLiteral("send_after"), sendAfter);
    }
    if (requestReadReceipt) {
        params.insert(QStringLiteral("request_read_receipt"), true);
    }
    if (pgpSign) {
        params.insert(QStringLiteral("pgp_sign"), true);
    }
    if (pgpEncrypt) {
        params.insert(QStringLiteral("pgp_encrypt"), true);
    }
    m_client->sendRequest(QStringLiteral("message.send"), params);
}

void MessageController::snoozeMessage(qint64 messageId, qint64 untilTs)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    params.insert(QStringLiteral("until_ts"), untilTs);
    m_client->sendRequest(QStringLiteral("message.snooze"), params);
    Q_EMIT messageRemoved(messageId);
}

void MessageController::setReplyReminder(qint64 messageId, qint64 remindAt)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    params.insert(QStringLiteral("remind_at"), remindAt);
    m_client->sendRequest(QStringLiteral("message.set_reply_reminder"), params);
    if (messageId == m_messageId) {
        m_replyReminderAt = remindAt;
        Q_EMIT messageChanged();
    }
}

void MessageController::sendReadReceipt(qint64 messageId, bool send)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    params.insert(QStringLiteral("send"), send);
    m_client->sendRequest(QStringLiteral("message.send_read_receipt"), params);
    if (messageId == m_messageId) {
        m_readReceiptSent = true;
        Q_EMIT messageChanged();
    }
}

void MessageController::unsubscribeMessage(qint64 messageId)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    m_unsubReqId = m_client->sendRequest(QStringLiteral("message.unsubscribe"), params);
}

void MessageController::moveMessage(qint64 messageId, qint64 targetFolderId)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    params.insert(QStringLiteral("target_folder_id"), targetFolderId);
    m_client->sendRequest(QStringLiteral("message.move"), params);
    Q_EMIT messageRemoved(messageId);
}

void MessageController::deleteMessagePermanently(qint64 messageId)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    m_client->sendRequest(QStringLiteral("message.delete_permanently"), params);
    if (m_messageId == messageId) {
        m_messageId = 0;
        Q_EMIT messageChanged();
    }
    Q_EMIT messageRemoved(messageId);
}

void MessageController::decryptPgpMessage(qint64 messageId)
{
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    m_pgpReqId = m_client->sendRequest(QStringLiteral("pgp.decrypt_message"), params);
}

void MessageController::prepareAttachmentPreview(qint64 attachmentId)
{
    QJsonObject params;
    params.insert(QStringLiteral("attachment_id"), attachmentId);
    const int reqId = m_client->sendRequest(QStringLiteral("attachment.get"), params);
    if (reqId > 0) {
        m_pendingPreviewIds.insert(reqId, attachmentId);
    }
}

void MessageController::copyToClipboard(const QString &text)
{
    if (QClipboard *cb = QGuiApplication::clipboard()) {
        cb->setText(text);
    }
}

void MessageController::openInBrowser()
{
    const QString tmpDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QString path = QDir(tmpDir).filePath(QStringLiteral("pelliper-msg-%1.html").arg(m_messageId));
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        const QString content = !m_rawTextHtml.isEmpty()
            ? m_rawTextHtml
            : QStringLiteral("<html><body><pre>%1</pre></body></html>").arg(m_textPlain.toHtmlEscaped());
        f.write(content.toUtf8());
        f.close();
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    }
}

void MessageController::openAttachment(qint64 attachmentId)
{
    QJsonObject params;
    params.insert(QStringLiteral("attachment_id"), attachmentId);
    const int reqId = m_client->sendRequest(QStringLiteral("attachment.get"), params);
    if (reqId > 0) {
        m_pendingAttAction.insert(reqId, QStringLiteral("__OPEN__"));
    }
}

void MessageController::saveAttachmentAs(qint64 attachmentId, const QUrl &destFileUrl)
{
    const QString destPath = destFileUrl.toLocalFile();
    if (destPath.isEmpty()) {
        return;
    }
    QJsonObject params;
    params.insert(QStringLiteral("attachment_id"), attachmentId);
    const int reqId = m_client->sendRequest(QStringLiteral("attachment.get"), params);
    if (reqId > 0) {
        m_pendingAttAction.insert(reqId, destPath);
    }
}

QString MessageController::sanitizeAttachmentFilename(const QString &rawName)
{
    QString normalized = rawName;
    normalized.replace(QLatin1Char('\\'), QLatin1Char('/'));
    normalized.remove(QLatin1Char('\0'));

    QString base = QFileInfo(normalized).fileName().trimmed();
    while (base.startsWith(QLatin1Char('.'))) {
        base.remove(0, 1);
    }
    base = base.trimmed();

    QString cleaned;
    cleaned.reserve(base.size());
    for (const QChar &ch : std::as_const(base)) {
        if (ch == QLatin1Char('/') || ch == QLatin1Char('\\')
            || ch.unicode() < 0x20 || ch.unicode() == 0x7f) {
            continue;
        }
        cleaned.append(ch);
    }
    if (cleaned.isEmpty() || cleaned == QStringLiteral(".") || cleaned == QStringLiteral("..")) {
        return QStringLiteral("attachment");
    }
    return cleaned;
}

void MessageController::saveAllAttachments(const QUrl &destDirUrl)
{
    if (!destDirUrl.isLocalFile()) {
        return;
    }
    const QString dirPath = destDirUrl.toLocalFile();
    const QFileInfo dirInfo(dirPath);
    const QString canonicalDir = dirInfo.canonicalFilePath();
    if (dirPath.isEmpty() || !dirInfo.isDir() || canonicalDir.isEmpty()) {
        return;
    }

    const QDir dir(canonicalDir);
    QSet<QString> reservedNames;
    for (const QVariant &v : std::as_const(m_attachments)) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("is_inline")).toBool()) {
            continue;
        }
        const qint64 attId = m.value(QStringLiteral("id")).toLongLong();
        const QString safeName = sanitizeAttachmentFilename(
            m.value(QStringLiteral("filename"), QStringLiteral("attachment")).toString());

        QString candidate = safeName;
        const QFileInfo nameInfo(safeName);
        const QString stem = nameInfo.completeBaseName().isEmpty() ? safeName : nameInfo.completeBaseName();
        const QString ext = nameInfo.suffix().isEmpty() ? QString() : (QLatin1Char('.') + nameInfo.suffix());
        int suffixNum = 1;
        while (reservedNames.contains(candidate) || QFileInfo::exists(dir.filePath(candidate))) {
            candidate = QStringLiteral("%1 (%2)%3").arg(stem).arg(suffixNum++).arg(ext);
        }

        const QString destPath = dir.filePath(candidate);
        if (QFileInfo(destPath).dir().canonicalPath() != canonicalDir) {
            continue;
        }
        reservedNames.insert(candidate);

        QJsonObject params;
        params.insert(QStringLiteral("attachment_id"), attId);
        const int reqId = m_client->sendRequest(QStringLiteral("attachment.get"), params);
        if (reqId > 0) {
            m_pendingAttAction.insert(reqId, destPath);
        }
    }
}

void MessageController::saveDraft(qint64 draftId,
                                  qint64 accountId,
                                  const QString &to,
                                  const QString &cc,
                                  const QString &bcc,
                                  const QString &subject,
                                  const QString &body)
{
    QJsonObject params;
    if (draftId > 0) {
        params.insert(QStringLiteral("draft_id"), draftId);
    }
    params.insert(QStringLiteral("account_id"), accountId);
    params.insert(QStringLiteral("to"), to);
    params.insert(QStringLiteral("cc"), cc);
    params.insert(QStringLiteral("bcc"), bcc);
    params.insert(QStringLiteral("subject"), subject);
    params.insert(QStringLiteral("body"), body);
    m_draftSaveReqId = m_client->sendRequest(QStringLiteral("draft.save"), params);
}

void MessageController::discardDraft(qint64 draftId)
{
    if (draftId <= 0) {
        return;
    }
    QJsonObject params;
    params.insert(QStringLiteral("draft_id"), draftId);
    m_client->sendRequest(QStringLiteral("draft.discard"), params);
}

void MessageController::fetchRawSource(qint64 messageId)
{
    if (messageId <= 0) {
        return;
    }
    QJsonObject params;
    params.insert(QStringLiteral("message_id"), messageId);
    m_rawReqId = m_client->sendRequest(QStringLiteral("message.get_raw"), params);
}

void MessageController::saveEml(const QUrl &destFileUrl, const QString &rawText)
{
    const QString path = destFileUrl.toLocalFile();
    if (path.isEmpty()) {
        return;
    }
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(rawText.toUtf8());
        f.close();
        Q_EMIT attachmentSaved(path);
    } else {
        Q_EMIT attachmentError(QStringLiteral("Failed to write %1").arg(path));
    }
}

void MessageController::exportPdf(const QUrl &destFileUrl)
{
    const QString path = destFileUrl.toLocalFile();
    if (path.isEmpty()) {
        return;
    }
    QPdfWriter writer(path);
    writer.setTitle(m_subject);
    QTextDocument doc;
    const QString bodyContent = !m_textHtml.isEmpty()
        ? m_textHtml
        : QStringLiteral("<pre>%1</pre>").arg(m_textPlain.toHtmlEscaped());
    doc.setHtml(QStringLiteral("<h2>%1</h2><p><b>From:</b> %2 &lt;%3&gt;<br/><b>To:</b> %4<br/><b>Date:</b> %5</p><hr/>%6")
                    .arg(m_subject.toHtmlEscaped(),
                         m_senderName.toHtmlEscaped(),
                         m_senderAddress.toHtmlEscaped(),
                         m_toText.toHtmlEscaped(),
                         m_dateText.toHtmlEscaped(),
                         bodyContent));
    doc.print(&writer);
    Q_EMIT attachmentSaved(path);
}

void MessageController::suggestContacts(const QString &query)
{
    if (query.trimmed().isEmpty()) {
        m_contactSuggestions.clear();
        Q_EMIT contactSuggestionsChanged();
        return;
    }
    QJsonObject params;
    params.insert(QStringLiteral("query"), query.trimmed());
    params.insert(QStringLiteral("limit"), 8);
    m_contactsReqId = m_client->sendRequest(QStringLiteral("contacts.suggest"), params);
}

void MessageController::onResponse(int id, const QJsonObject &result, const QJsonObject &error)
{
    if (id == m_pgpReqId) {
        m_pgpReqId = -1;
        if (!error.isEmpty()) {
            Q_EMIT pgpDecrypted(false, QString(), QString(), error.value(QStringLiteral("message")).toString());
        } else {
            const QString pt = result.value(QStringLiteral("plaintext")).toString();
            const bool verified = result.value(QStringLiteral("verified")).toBool();
            const QString details = result.value(QStringLiteral("details")).toString();
            if (!pt.isEmpty()) {
                m_textPlain = pt;
                Q_EMIT messageChanged();
            }
            Q_EMIT pgpDecrypted(verified, pt, details, QString());
        }
        return;
    }
    if (m_pendingPreviewIds.contains(id)) {
        const qint64 attId = m_pendingPreviewIds.take(id);
        if (!error.isEmpty()) {
            Q_EMIT attachmentError(error.value(QStringLiteral("message")).toString());
        } else {
            Q_EMIT attachmentPreviewReady(
                attId,
                result.value(QStringLiteral("filename")).toString(),
                result.value(QStringLiteral("mime_type")).toString(),
                result.value(QStringLiteral("local_path")).toString());
        }
        return;
    }
    if (id == m_unsubReqId) {
        m_unsubReqId = -1;
        if (!error.isEmpty()) {
            Q_EMIT unsubscribeCompleted(false, QString(), QString(), error.value(QStringLiteral("message")).toString());
        } else {
            const bool unsub = result.value(QStringLiteral("unsubscribed")).toBool();
            const QString method = result.value(QStringLiteral("method")).toString();
            QString target = result.value(QStringLiteral("url")).toString();
            if (target.isEmpty()) {
                target = result.value(QStringLiteral("to")).toString();
            }
            if (!unsub && method == QStringLiteral("url") && !target.isEmpty()) {
                QDesktopServices::openUrl(QUrl(target));
            }
            Q_EMIT unsubscribeCompleted(unsub, method, target, QString());
        }
        return;
    }
    if (id == m_contactsReqId) {
        m_contactsReqId = -1;
        m_contactSuggestions.clear();
        if (error.isEmpty()) {
            const QJsonArray arr = result.value(QStringLiteral("contacts")).toArray();
            for (const auto &v : arr) {
                m_contactSuggestions.append(v.toObject().toVariantMap());
            }
        }
        Q_EMIT contactSuggestionsChanged();
        return;
    }
    if (id == m_rawReqId) {
        m_rawReqId = -1;
        if (error.isEmpty()) {
            Q_EMIT rawSourceReady(result.value(QStringLiteral("raw")).toString());
        }
        return;
    }
    if (id == m_draftSaveReqId) {
        m_draftSaveReqId = -1;
        if (error.isEmpty()) {
            Q_EMIT draftSaved(result.value(QStringLiteral("draft_id")).toInteger());
        }
        return;
    }
    if (m_pendingInlineAtts.contains(id)) {
        const QString cid = m_pendingInlineAtts.take(id);
        if (error.isEmpty()) {
            const QString localPath = result.value(QStringLiteral("local_path")).toString();
            if (!localPath.isEmpty()) {
                m_inlineCidPaths.insert(cid, localPath);
                m_textHtml = resolveInlineCids(m_rawTextHtml);
                Q_EMIT messageChanged();
            }
        }
        return;
    }

    if (m_pendingAttAction.contains(id)) {
        const QString action = m_pendingAttAction.take(id);
        if (!error.isEmpty()) {
            Q_EMIT attachmentError(error.value(QStringLiteral("message")).toString());
            return;
        }
        const QString localPath = result.value(QStringLiteral("local_path")).toString();
        if (localPath.isEmpty()) {
            Q_EMIT attachmentError(QStringLiteral("Attachment download failed"));
            return;
        }
        if (action == QStringLiteral("__OPEN__")) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(localPath));
        } else {
            if (QFile::exists(action)) {
                QFile::remove(action);
            }
            if (QFile::copy(localPath, action)) {
                Q_EMIT attachmentSaved(action);
            } else {
                Q_EMIT attachmentError(QStringLiteral("Failed to write %1").arg(action));
            }
        }
        return;
    }

    if (id != m_getReqId || !error.isEmpty()) {
        return;
    }
    m_getReqId = -1;

    const QJsonObject m = result.value(QStringLiteral("message")).toObject();
    if (m.isEmpty()) {
        return;
    }

    m_messageId = m.value(QStringLiteral("id")).toInteger();
    m_accountId = m.value(QStringLiteral("account_id")).toInteger();
    m_subject = m.value(QStringLiteral("subject")).toString();
    extractFirstAddress(m.value(QStringLiteral("from_json")).toString(), m_senderName, m_senderAddress);
    m_toText = formatAddressList(m.value(QStringLiteral("to_json")).toString());
    m_ccText = formatAddressList(m.value(QStringLiteral("cc_json")).toString());
    m_bccText = formatAddressList(m.value(QStringLiteral("bcc_json")).toString());

    m_dateTs = m.value(QStringLiteral("date_ts")).toInteger();
    m_dateText = formatFullDate(m_dateTs);

    m_textPlain = m.value(QStringLiteral("text_plain")).toString();
    m_rawTextHtml = m.value(QStringLiteral("text_html")).toString();
    m_bodySynced = m.value(QStringLiteral("body_synced")).toBool();
    const int flags = m.value(QStringLiteral("flags_bitmask")).toInt();
    m_unread = (flags & 1) == 0;
    m_starred = (flags & 2) != 0;
    m_dispositionNotificationTo = m.value(QStringLiteral("disposition_notification_to")).toString();
    m_readReceiptSent = m.value(QStringLiteral("read_receipt_sent")).toBool();
    m_listUnsubscribe = m.value(QStringLiteral("list_unsubscribe")).toString();
    m_listUnsubscribePost = m.value(QStringLiteral("list_unsubscribe_post")).toBool();
    m_snoozedUntil = m.value(QStringLiteral("snoozed_until")).toInteger();
    m_replyReminderAt = m.value(QStringLiteral("reply_reminder_at")).toInteger();
    m_otpCode = m.value(QStringLiteral("otp_code")).toString();
    m_dkimStatus.clear();
    m_dmarcStatus.clear();
    m_spfStatus.clear();
    m_bimiVerified = false;
    const QString authJson = m.value(QStringLiteral("auth_results_json")).toString();
    if (!authJson.isEmpty()) {
        const QJsonObject authObj = QJsonDocument::fromJson(authJson.toUtf8()).object();
        m_dkimStatus = authObj.value(QStringLiteral("dkim")).toString();
        m_dmarcStatus = authObj.value(QStringLiteral("dmarc")).toString();
        m_spfStatus = authObj.value(QStringLiteral("spf")).toString();
        m_bimiVerified = authObj.value(QStringLiteral("bimi")).toBool();
    }

    m_attachments.clear();
    m_inlineCidPaths.clear();
    m_pendingInlineAtts.clear();
    const QJsonArray atts = m.value(QStringLiteral("attachments")).toArray();
    for (const auto &v : atts) {
        const QJsonObject attObj = v.toObject();
        m_attachments.append(attObj.toVariantMap());
        QString cid = attObj.value(QStringLiteral("content_id")).toString().trimmed();
        if (cid.startsWith(QLatin1Char('<')) && cid.endsWith(QLatin1Char('>'))) {
            cid = cid.mid(1, cid.size() - 2);
        }
        if (!cid.isEmpty()) {
            const QString localPath = attObj.value(QStringLiteral("local_path")).toString();
            if (!localPath.isEmpty()) {
                m_inlineCidPaths.insert(cid, localPath);
            } else {
                const qint64 attId = attObj.value(QStringLiteral("id")).toInteger();
                if (attId > 0) {
                    QJsonObject params;
                    params.insert(QStringLiteral("attachment_id"), attId);
                    const int reqId = m_client->sendRequest(QStringLiteral("attachment.get"), params);
                    if (reqId > 0) {
                        m_pendingInlineAtts.insert(reqId, cid);
                    }
                }
            }
        }
    }
    m_textHtml = resolveInlineCids(m_rawTextHtml);

    m_threadMessages.clear();
    const QJsonArray threadArr = result.value(QStringLiteral("thread")).toArray();
    for (int i = 0; i < threadArr.size(); ++i) {
        const QJsonObject tm = threadArr.at(i).toObject();
        QString sName;
        QString sAddr;
        extractFirstAddress(tm.value(QStringLiteral("from_json")).toString(), sName, sAddr);
        const qint64 mts = tm.value(QStringLiteral("date_ts")).toInteger();
        const int mflags = tm.value(QStringLiteral("flags_bitmask")).toInt();
        const bool isUnread = (mflags & 1) == 0;
        const bool isLatest = (i == threadArr.size() - 1);

        QVariantMap entry;
        entry.insert(QStringLiteral("id"), tm.value(QStringLiteral("id")).toInteger());
        entry.insert(QStringLiteral("senderName"), sName);
        entry.insert(QStringLiteral("senderAddress"), sAddr);
        entry.insert(QStringLiteral("dateTs"), mts);
        entry.insert(QStringLiteral("dateText"), formatShortDate(mts));
        entry.insert(QStringLiteral("snippet"), tm.value(QStringLiteral("snippet")).toString());
        entry.insert(QStringLiteral("textPlain"), tm.value(QStringLiteral("text_plain")).toString());
        entry.insert(QStringLiteral("textHtml"), tm.value(QStringLiteral("text_html")).toString());
        entry.insert(QStringLiteral("bodySynced"), tm.value(QStringLiteral("body_synced")).toBool());
        entry.insert(QStringLiteral("unread"), isUnread);
        entry.insert(QStringLiteral("expanded"), isLatest || isUnread);
        m_threadMessages.append(entry);
    }

    Q_EMIT messageChanged();
}

void MessageController::onNotification(const QString &method, const QJsonObject &params)
{
    if (method == QStringLiteral("message.body_ready")) {
        if (params.value(QStringLiteral("message_id")).toInteger() == m_messageId && m_messageId > 0) {
            openMessage(m_accountId, m_messageId);
        }
    } else if (method == QStringLiteral("outbox.status")) {
        Q_EMIT outboxStatus(
            params.value(QStringLiteral("status")).toString(),
            params.value(QStringLiteral("error")).toString());
    } else if (method == QStringLiteral("message.snooze_woke")) {
        Q_EMIT reminderTriggered(
            params.value(QStringLiteral("message_id")).toInteger(),
            params.value(QStringLiteral("subject")).toString(),
            QStringLiteral("snooze"));
    } else if (method == QStringLiteral("message.reply_reminder")) {
        Q_EMIT reminderTriggered(
            params.value(QStringLiteral("message_id")).toInteger(),
            params.value(QStringLiteral("subject")).toString(),
            QStringLiteral("reply_reminder"));
    }
}

void MessageController::extractFirstAddress(const QString &jsonStr, QString &nameOut, QString &addrOut)
{
    const QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
    if (doc.isArray() && !doc.array().isEmpty()) {
        const QJsonObject first = doc.array().first().toObject();
        nameOut = first.value(QStringLiteral("name")).toString();
        addrOut = first.value(QStringLiteral("address")).toString();
        if (nameOut.isEmpty()) {
            nameOut = addrOut;
        }
        return;
    }
    nameOut = jsonStr;
    addrOut = jsonStr;
}

QString MessageController::formatAddressList(const QString &jsonStr)
{
    const QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
    if (!doc.isArray()) {
        return jsonStr;
    }
    QStringList parts;
    for (const auto &v : doc.array()) {
        const QJsonObject o = v.toObject();
        const QString name = o.value(QStringLiteral("name")).toString();
        const QString addr = o.value(QStringLiteral("address")).toString();
        parts.append(name.isEmpty() ? addr : QStringLiteral("%1 <%2>").arg(name, addr));
    }
    return parts.join(QStringLiteral(", "));
}

QString MessageController::resolveInlineCids(const QString &html) const
{
    if (html.isEmpty() || m_inlineCidPaths.isEmpty()) {
        return html;
    }
    QString out = html;
    for (auto it = m_inlineCidPaths.constBegin(); it != m_inlineCidPaths.constEnd(); ++it) {
#ifdef HAVE_WEBENGINE
        const QString token = CidSchemeHandler::registerFile(it.value());
        if (token.isEmpty()) {
            continue;
        }
        const QString url = QStringLiteral("pelliper-cid:///%1").arg(token);
#else
        const QString url = QUrl::fromLocalFile(it.value()).toString();
#endif
        out.replace(QStringLiteral("cid:%1").arg(it.key()), url, Qt::CaseInsensitive);
    }
    return out;
}
