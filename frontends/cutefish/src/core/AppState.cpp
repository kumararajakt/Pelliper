#include "core/AppState.h"

namespace pelliper::core {

using JsonValue = cutefish::base::json::Value;

namespace {

MessageSummary parseSummary(const JsonValue& obj)
{
    MessageSummary item;
    item.id = obj["id"].toInt(obj["message_id"].toInt());
    item.accountId = obj["account_id"].toInt();
    item.folderId = obj["folder_id"].toInt();
    item.subject = obj["subject"].toString("(No Subject)");
    item.fromName = obj["from_name"].toString();
    item.fromAddr = obj["from_addr"].toString();
    item.snippet = obj["snippet"].toString();
    item.dateTs = obj["date_ts"].toInt();
    item.isRead = obj["is_read"].toBool();
    item.isStarred = obj["is_starred"].toBool();
    item.bodySynced = obj["body_synced"].toBool();
    return item;
}

} // namespace

AppState::AppState(UnixSocketClient& client, SettingsStore& settings)
    : m_client(client)
    , m_settings(settings)
{
    m_client.onConnectionChanged = [this](bool connected) {
        if (connected) {
            m_client.sendRequest("daemon.status");
            refreshAccounts();
            refreshFolders();
        }
    };

    m_client.onNotification = [this](std::string_view method, const JsonValue& params) {
        handleNotification(method, params);
    };
}

void AppState::refreshAccounts()
{
    m_client.sendRequest("account.list", JsonValue::object(), [this](const JsonValue& result, const JsonValue& error) {
        if (!error.isNull() || !result.isObject()) {
            return;
        }
        m_accounts.clear();
        for (const auto& entry : result["accounts"].toArray()) {
            AccountInfo acc;
            acc.id = entry["id"].toInt();
            acc.email = entry["email"].toString();
            acc.displayName = entry["display_name"].toString();
            acc.enabled = entry["enabled"].toBool(true);
            m_accounts.push_back(std::move(acc));
        }
        if (onAccountsChanged) {
            onAccountsChanged();
        }
    });
}

void AppState::refreshFolders()
{
    m_client.sendRequest("folder.list", JsonValue::object(), [this](const JsonValue& result, const JsonValue& error) {
        if (!error.isNull() || !result.isObject()) {
            return;
        }
        m_folders.clear();
        for (const auto& entry : result["folders"].toArray()) {
            FolderInfo folder;
            folder.id = entry["id"].toInt();
            folder.accountId = entry["account_id"].toInt();
            folder.name = entry["name"].toString();
            folder.fullPath = entry["full_path"].toString();
            folder.role = entry["role"].toString(entry["special_use"].toString());
            folder.unreadCount = static_cast<int>(entry["unread_count"].toInt());
            folder.totalCount = static_cast<int>(entry["total_count"].toInt());
            m_folders.push_back(std::move(folder));
        }
        if (onFoldersChanged) {
            onFoldersChanged();
        }
    });
}

void AppState::loadMessages(int64_t folderId, int limit, int offset)
{
    m_activeFolderId = folderId;
    JsonValue params = JsonValue::object({
        {"folder_id", JsonValue(folderId)},
        {"limit", JsonValue(limit)},
        {"offset", JsonValue(offset)},
    });

    m_client.sendRequest("message.list", std::move(params), [this, offset](const JsonValue& result, const JsonValue& error) {
        if (!error.isNull() || !result.isObject()) {
            return;
        }
        if (offset == 0) {
            m_messages.clear();
        }
        for (const auto& entry : result["messages"].toArray()) {
            m_messages.push_back(parseSummary(entry));
        }
        if (onMessagesChanged) {
            onMessagesChanged();
        }
    });
}

void AppState::openMessage(int64_t accountId, int64_t messageId)
{
    JsonValue params = JsonValue::object({
        {"account_id", JsonValue(accountId)},
        {"message_id", JsonValue(messageId)},
    });

    m_client.sendRequest("message.get", std::move(params), [this](const JsonValue& result, const JsonValue& error) {
        if (!error.isNull() || !result.isObject()) {
            return;
        }
        const JsonValue& msg = result.contains("message") ? result["message"] : result;
        m_activeMessage = MessageDetail{};
        m_activeMessage.summary = parseSummary(msg);
        m_activeMessage.to = msg["to"].toString();
        m_activeMessage.cc = msg["cc"].toString();
        m_activeMessage.textPlain = msg["text_plain"].toString();
        m_activeMessage.textHtml = msg["text_html"].toString();

        for (const auto& att : msg["attachments"].toArray()) {
            AttachmentInfo info;
            info.id = att["id"].toInt();
            info.filename = att["filename"].toString();
            info.mimeType = att["mime_type"].toString();
            info.size = att["size"].toInt();
            info.contentId = att["content_id"].toString();
            info.isInline = att["is_inline"].toBool();
            m_activeMessage.attachments.push_back(std::move(info));
        }

        if (onActiveMessageChanged) {
            onActiveMessageChanged();
        }
    });
}

void AppState::searchMessages(const std::string& query, bool serverSearch)
{
    if (query.empty()) {
        m_activeSearchId = 0;
        if (m_activeFolderId > 0) {
            loadMessages(m_activeFolderId);
        }
        return;
    }

    m_activeSearchId++;
    JsonValue params = JsonValue::object({
        {"query", JsonValue(query)},
        {"limit", JsonValue(100)},
        {"server_search", JsonValue(serverSearch)},
        {"search_id", JsonValue(m_activeSearchId)},
    });
    if (m_activeFolderId > 0) {
        params.insert("folder_id", JsonValue(m_activeFolderId));
    }

    m_client.sendRequest("message.search", std::move(params), [this](const JsonValue& result, const JsonValue& error) {
        if (!error.isNull() || !result.isObject()) {
            return;
        }
        m_messages.clear();
        for (const auto& entry : result["messages"].toArray()) {
            m_messages.push_back(parseSummary(entry));
        }
        if (onMessagesChanged) {
            onMessagesChanged();
        }
    });
}

void AppState::setMessageFlags(int64_t accountId, int64_t messageId, const std::string& flag, bool value)
{
    JsonValue params = JsonValue::object({
        {"account_id", JsonValue(accountId)},
        {"message_id", JsonValue(messageId)},
        {flag, JsonValue(value)},
    });
    m_client.sendRequest("message.set_flags", std::move(params));

    for (auto& msg : m_messages) {
        if (msg.id == messageId) {
            if (flag == "is_read") {
                msg.isRead = value;
            } else if (flag == "is_starred") {
                msg.isStarred = value;
            }
        }
    }
    if (m_activeMessage.summary.id == messageId) {
        if (flag == "is_read") {
            m_activeMessage.summary.isRead = value;
        } else if (flag == "is_starred") {
            m_activeMessage.summary.isStarred = value;
        }
        if (onActiveMessageChanged) {
            onActiveMessageChanged();
        }
    }
    if (onMessagesChanged) {
        onMessagesChanged();
    }
}

void AppState::deleteMessage(int64_t accountId, int64_t messageId)
{
    JsonValue params = JsonValue::object({
        {"account_id", JsonValue(accountId)},
        {"message_id", JsonValue(messageId)},
    });
    m_client.sendRequest("message.delete", std::move(params));

    std::erase_if(m_messages, [messageId](const MessageSummary& msg) {
        return msg.id == messageId;
    });
    if (m_activeMessage.summary.id == messageId) {
        m_activeMessage = MessageDetail{};
        if (onActiveMessageChanged) {
            onActiveMessageChanged();
        }
    }
    if (onMessagesChanged) {
        onMessagesChanged();
    }
}

void AppState::fetchAttachment(int64_t attachmentId,
                               std::function<void(const std::string& localPath, const std::string& error)> callback)
{
    JsonValue params = JsonValue::object({
        {"attachment_id", JsonValue(attachmentId)},
    });
    m_client.sendRequest("attachment.get", std::move(params),
                         [cb = std::move(callback)](const JsonValue& result, const JsonValue& error) {
                             if (!cb) {
                                 return;
                             }
                             if (!error.isNull()) {
                                 cb({}, error["message"].toString("Attachment download failed"));
                                 return;
                             }
                             cb(result["local_path"].toString(), {});
                         });
}

void AppState::sendMessage(int64_t accountId,
                           const std::string& to,
                           const std::string& cc,
                           const std::string& subject,
                           const std::string& bodyText,
                           const std::vector<std::string>& attachmentPaths,
                           std::function<void(const std::string& error)> callback)
{
    JsonValue attArray(JsonValue::Array{});
    for (const auto& p : attachmentPaths) {
        attArray.append(JsonValue(p));
    }
    JsonValue params = JsonValue::object({
        {"account_id", JsonValue(accountId)},
        {"to", JsonValue(to)},
        {"cc", JsonValue(cc)},
        {"subject", JsonValue(subject)},
        {"body_text", JsonValue(bodyText)},
        {"attachment_paths", std::move(attArray)},
    });

    m_client.sendRequest("message.send", std::move(params),
                         [cb = std::move(callback)](const JsonValue&, const JsonValue& error) {
                             if (cb) {
                                 cb(error.isNull() ? std::string{} : error["message"].toString("Send failed"));
                             }
                         });
}

void AppState::saveDraft(int64_t draftId,
                         int64_t accountId,
                         const std::string& to,
                         const std::string& cc,
                         const std::string& subject,
                         const std::string& bodyText,
                         std::function<void(int64_t draftId, const std::string& error)> callback)
{
    JsonValue params = JsonValue::object({
        {"account_id", JsonValue(accountId)},
        {"to", JsonValue(to)},
        {"cc", JsonValue(cc)},
        {"subject", JsonValue(subject)},
        {"body_text", JsonValue(bodyText)},
    });
    if (draftId > 0) {
        params.insert("draft_id", JsonValue(draftId));
    }

    m_client.sendRequest("draft.save", std::move(params),
                         [cb = std::move(callback)](const JsonValue& result, const JsonValue& error) {
                             if (!cb) {
                                 return;
                             }
                             if (!error.isNull()) {
                                 cb(0, error["message"].toString("Draft save failed"));
                                 return;
                             }
                             cb(result["draft_id"].toInt(), {});
                         });
}

void AppState::autoconfigAccount(const std::string& email,
                                 std::function<void(const JsonValue& result, const std::string& error)> callback)
{
    JsonValue params = JsonValue::object({
        {"email", JsonValue(email)},
    });
    m_client.sendRequest("account.autoconfig", std::move(params),
                         [cb = std::move(callback)](const JsonValue& result, const JsonValue& error) {
                             if (cb) {
                                 cb(result, error.isNull() ? std::string{} : error["message"].toString("Autoconfig failed"));
                             }
                         });
}

void AppState::addAccount(JsonValue params, std::function<void(const std::string& error)> callback)
{
    m_client.sendRequest("account.test_and_add", std::move(params),
                         [this, cb = std::move(callback)](const JsonValue&, const JsonValue& error) {
                             if (error.isNull()) {
                                 refreshAccounts();
                                 refreshFolders();
                             }
                             if (cb) {
                                 cb(error.isNull() ? std::string{} : error["message"].toString("Account setup failed"));
                             }
                         });
}

void AppState::removeAccount(int64_t accountId, std::function<void(const std::string& error)> callback)
{
    JsonValue params = JsonValue::object({
        {"account_id", JsonValue(accountId)},
    });
    m_client.sendRequest("account.remove", std::move(params),
                         [this, cb = std::move(callback)](const JsonValue&, const JsonValue& error) {
                             if (error.isNull()) {
                                 refreshAccounts();
                                 refreshFolders();
                             }
                             if (cb) {
                                 cb(error.isNull() ? std::string{} : error["message"].toString("Remove failed"));
                             }
                         });
}

void AppState::handleNotification(std::string_view method, const JsonValue& params)
{
    if (method == "sync.state_changed") {
        const int64_t accountId = params["account_id"].toInt();
        const std::string state = params["state"].toString();
        const std::string detail = params["detail"].toString();
        for (auto& acc : m_accounts) {
            if (acc.id == accountId) {
                acc.syncState = state;
                acc.syncDetail = detail;
            }
        }
        if (onAccountsChanged) {
            onAccountsChanged();
        }
        return;
    }

    if (method == "folder.updated") {
        const int64_t folderId = params["folder_id"].toInt();
        const int unread = static_cast<int>(params["unread_count"].toInt());
        const int total = static_cast<int>(params["total_count"].toInt());
        for (auto& folder : m_folders) {
            if (folder.id == folderId) {
                folder.unreadCount = unread;
                folder.totalCount = total;
            }
        }
        if (onFoldersChanged) {
            onFoldersChanged();
        }
        return;
    }

    if (method == "message.new") {
        const int64_t folderId = params["folder_id"].toInt();
        const auto& summaries = params["summaries"].toArray();
        if (folderId == m_activeFolderId) {
            for (const auto& entry : summaries) {
                m_messages.insert(m_messages.begin(), parseSummary(entry));
            }
            if (onMessagesChanged) {
                onMessagesChanged();
            }
        }
        if (onNewMessageNotification && !summaries.empty()) {
            onNewMessageNotification(parseSummary(summaries.front()));
        }
        return;
    }

    if (method == "search.results_appended") {
        const int searchId = static_cast<int>(params["search_id"].toInt());
        if (searchId == m_activeSearchId) {
            for (const auto& entry : params["summaries"].toArray()) {
                m_messages.push_back(parseSummary(entry));
            }
            if (onMessagesChanged) {
                onMessagesChanged();
            }
        }
        return;
    }

    if (method == "message.body_ready") {
        const int64_t msgId = params["message_id"].toInt();
        const std::string snippet = params["snippet"].toString();
        for (auto& msg : m_messages) {
            if (msg.id == msgId) {
                msg.snippet = snippet;
                msg.bodySynced = true;
            }
        }
        if (onMessagesChanged) {
            onMessagesChanged();
        }
    }
}

} // namespace pelliper::core
