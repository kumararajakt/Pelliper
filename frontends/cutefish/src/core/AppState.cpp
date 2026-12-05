#include "core/AppState.h"

#include <algorithm>
#include <ctime>
#include <iostream>

namespace pelliper::core {

using JsonValue = cutefish::base::json::Value;

namespace {

void parseFirstAddress(const std::string& addrJson, std::string& outName, std::string& outAddr)
{
    if (addrJson.empty()) {
        return;
    }
    auto parsed = JsonValue::parse(addrJson);
    if (!parsed || !parsed->isArray() || parsed->size() == 0) {
        return;
    }
    const auto& first = (*parsed)[size_t(0)];
    outName = first["name"].toString();
    outAddr = first["address"].toString();
}

std::string formatAddressList(const std::string& addrJson)
{
    if (addrJson.empty()) {
        return {};
    }
    auto parsed = JsonValue::parse(addrJson);
    if (!parsed || !parsed->isArray()) {
        return {};
    }
    std::string out;
    for (const auto& entry : parsed->toArray()) {
        const std::string name = entry["name"].toString();
        const std::string addr = entry["address"].toString();
        if (addr.empty() && name.empty()) {
            continue;
        }
        if (!out.empty()) {
            out += ", ";
        }
        if (!name.empty() && !addr.empty()) {
            out += name + " <" + addr + ">";
        } else {
            out += name.empty() ? addr : name;
        }
    }
    return out;
}

MessageSummary parseSummary(const JsonValue& obj)
{
    MessageSummary item;
    item.id = obj["id"].toInt(obj["message_id"].toInt());
    item.accountId = obj["account_id"].toInt();
    item.folderId = obj["folder_id"].toInt();
    item.subject = obj["subject"].toString("(No Subject)");
    if (item.subject.empty()) {
        item.subject = "(No Subject)";
    }
    parseFirstAddress(obj["from_json"].toString(), item.fromName, item.fromAddr);
    if (item.fromName.empty() && item.fromAddr.empty()) {
        item.fromName = obj["from_name"].toString();
        item.fromAddr = obj["from_addr"].toString();
    }
    item.snippet = obj["snippet"].toString();
    item.dateTs = obj["date_ts"].toInt();
    if (obj.contains("flags_bitmask")) {
        const int flags = static_cast<int>(obj["flags_bitmask"].toInt());
        item.isRead = (flags & 1) != 0;
        item.isStarred = (flags & 2) != 0;
    } else {
        item.isRead = obj["is_read"].toBool();
        item.isStarred = obj["is_starred"].toBool();
    }
    item.bodySynced = obj["body_synced"].toBool();
    item.threadCount = std::max(1, static_cast<int>(obj["thread_count"].toInt(1)));
    return item;
}

std::string formatDateTs(int64_t ts)
{
    if (ts <= 0) {
        return {};
    }
    const std::time_t t = static_cast<std::time_t>(ts);
    std::tm tmBuf{};
    if (!localtime_r(&t, &tmBuf)) {
        return {};
    }
    char buf[64];
    if (std::strftime(buf, sizeof(buf), "%b %d, %I:%M %p", &tmBuf) == 0) {
        return {};
    }
    return std::string(buf);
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
            folder.accountEmail = entry["account_email"].toString();
            folder.name = entry["name"].toString();
            folder.fullPath = entry["full_path"].toString();
            folder.delimiter = entry["delimiter"].toString("/");
            if (folder.delimiter.empty()) {
                folder.delimiter = "/";
            }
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
    m_activeFolderRole.clear();
    m_activeQuery.clear();
    m_currentLimit = limit;
    m_loadingMore = true;
    m_hasMore = true;
    m_activeSearchId++;
    JsonValue params = JsonValue::object({
        {"folder_id", JsonValue(folderId)},
        {"query", JsonValue("")},
        {"limit", JsonValue(limit)},
        {"server_search", JsonValue(false)},
        {"search_id", JsonValue(m_activeSearchId)},
    });

    m_client.sendRequest("message.search", std::move(params), [this, limit, offset](const JsonValue& result, const JsonValue& error) {
        m_loadingMore = false;
        if (!error.isNull() || !result.isObject()) {
            return;
        }
        if (offset == 0) {
            m_messages.clear();
        }
        const auto& arr = result["messages"].toArray();
        for (const auto& entry : arr) {
            m_messages.push_back(parseSummary(entry));
        }
        m_hasMore = static_cast<int>(arr.size()) >= limit;
        if (onMessagesChanged) {
            onMessagesChanged();
        }
    });
}

void AppState::loadMessagesByRole(const std::string& folderRole, int limit)
{
    m_activeFolderId = 0;
    m_activeFolderRole = folderRole;
    m_activeQuery.clear();
    m_currentLimit = limit;
    m_loadingMore = true;
    m_hasMore = true;
    m_activeSearchId++;
    JsonValue params = JsonValue::object({
        {"folder_role", JsonValue(folderRole)},
        {"query", JsonValue("")},
        {"limit", JsonValue(limit)},
        {"server_search", JsonValue(false)},
        {"search_id", JsonValue(m_activeSearchId)},
    });

    m_client.sendRequest("message.search", std::move(params), [this, limit](const JsonValue& result, const JsonValue& error) {
        m_loadingMore = false;
        if (!error.isNull() || !result.isObject()) {
            return;
        }
        m_messages.clear();
        const auto& arr = result["messages"].toArray();
        for (const auto& entry : arr) {
            m_messages.push_back(parseSummary(entry));
        }
        m_hasMore = static_cast<int>(arr.size()) >= limit;
        if (onMessagesChanged) {
            onMessagesChanged();
        }
    });
}

void AppState::loadMoreMessages()
{
    if (m_loadingMore || !m_hasMore || (m_activeFolderId <= 0 && m_activeFolderRole.empty())) {
        return;
    }
    m_loadingMore = true;
    m_currentLimit += 100;
    const int reqLimit = m_currentLimit;
    m_activeSearchId++;

    JsonValue params = JsonValue::object({
        {"query", JsonValue(m_activeQuery)},
        {"limit", JsonValue(reqLimit)},
        {"server_search", JsonValue(false)},
        {"search_id", JsonValue(m_activeSearchId)},
    });
    if (m_activeFolderId > 0) {
        params.insert("folder_id", JsonValue(m_activeFolderId));
    } else if (!m_activeFolderRole.empty()) {
        params.insert("folder_role", JsonValue(m_activeFolderRole));
    }

    m_client.sendRequest("message.search", std::move(params), [this, reqLimit](const JsonValue& result, const JsonValue& error) {
        m_loadingMore = false;
        if (!error.isNull() || !result.isObject()) {
            return;
        }
        const auto& arr = result["messages"].toArray();
        m_messages.clear();
        for (const auto& entry : arr) {
            m_messages.push_back(parseSummary(entry));
        }
        m_hasMore = static_cast<int>(arr.size()) >= reqLimit;
        if (onMessagesChanged) {
            onMessagesChanged();
        }
    });
}

void AppState::prefetchVisibleBodies(size_t firstRow, size_t lastRow)
{
    if (m_messages.empty()) {
        return;
    }
    const size_t start = std::min(firstRow, m_messages.size() - 1);
    const size_t end = std::min(m_messages.size() - 1, lastRow + 15);
    std::unordered_map<int64_t, JsonValue::Array> byAccount;
    for (size_t i = start; i <= end; ++i) {
        const auto& m = m_messages[i];
        if (!m.bodySynced && m.id > 0) {
            byAccount[m.accountId].push_back(JsonValue(m.id));
        }
    }
    for (auto& [accountId, ids] : byAccount) {
        m_client.sendRequest("message.prefetch_bodies", JsonValue::object({
            {"account_id", JsonValue(accountId)},
            {"message_ids", JsonValue(std::move(ids))},
        }));
    }
}

void AppState::openMessage(int64_t accountId, int64_t messageId)
{
    for (const auto& msg : m_messages) {
        if (msg.id == messageId && !msg.isRead) {
            setMessageFlags(accountId, messageId, "is_read", true);
            break;
        }
    }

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
        m_activeMessage.to = formatAddressList(msg["to_json"].toString());
        if (m_activeMessage.to.empty()) {
            m_activeMessage.to = msg["to"].toString();
        }
        m_activeMessage.cc = formatAddressList(msg["cc_json"].toString());
        if (m_activeMessage.cc.empty()) {
            m_activeMessage.cc = msg["cc"].toString();
        }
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

        const auto& threadArr = result["thread"].toArray();
        for (size_t i = 0; i < threadArr.size(); ++i) {
            const auto& tm = threadArr[i];
            ThreadMessage entry;
            entry.id = tm["id"].toInt();
            parseFirstAddress(tm["from_json"].toString(), entry.senderName, entry.senderAddress);
            entry.dateText = formatDateTs(tm["date_ts"].toInt());
            entry.snippet = tm["snippet"].toString();
            entry.textPlain = tm["text_plain"].toString();
            entry.textHtml = tm["text_html"].toString();
            entry.bodySynced = tm["body_synced"].toBool();
            const int flags = static_cast<int>(tm["flags_bitmask"].toInt());
            entry.isRead = (flags & 1) != 0;
            const bool isLatest = (i + 1 == threadArr.size());
            entry.expanded = isLatest || !entry.isRead;
            m_activeMessage.threadMessages.push_back(std::move(entry));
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
        m_activeQuery.clear();
        if (m_activeFolderId > 0) {
            loadMessages(m_activeFolderId);
        } else if (!m_activeFolderRole.empty()) {
            loadMessagesByRole(m_activeFolderRole);
        }
        return;
    }

    m_activeQuery = query;
    m_currentLimit = 100;
    m_hasMore = true;
    m_activeSearchId++;
    JsonValue params = JsonValue::object({
        {"query", JsonValue(query)},
        {"limit", JsonValue(100)},
        {"server_search", JsonValue(serverSearch)},
        {"search_id", JsonValue(m_activeSearchId)},
    });
    if (m_activeFolderId > 0) {
        params.insert("folder_id", JsonValue(m_activeFolderId));
    } else if (!m_activeFolderRole.empty()) {
        params.insert("folder_role", JsonValue(m_activeFolderRole));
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
                if (msg.isRead != value) {
                    for (auto& folder : m_folders) {
                        if (folder.id == msg.folderId) {
                            folder.unreadCount = std::max(0, folder.unreadCount + (value ? -1 : 1));
                            if (onFoldersChanged) {
                                onFoldersChanged();
                            }
                            break;
                        }
                    }
                }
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

void AppState::archiveMessage(int64_t messageId)
{
    JsonValue params = JsonValue::object({
        {"message_id", JsonValue(messageId)},
    });
    m_client.sendRequest("message.archive", std::move(params));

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

void AppState::markFolderAsRead(int64_t folderId)
{
    if (folderId <= 0) {
        return;
    }
    m_client.sendRequest("folder.mark_all_read", JsonValue::object({{"folder_id", JsonValue(folderId)}}));
    for (auto& folder : m_folders) {
        if (folder.id == folderId) {
            folder.unreadCount = 0;
        }
    }
    if (m_activeFolderId == folderId) {
        for (auto& msg : m_messages) {
            msg.isRead = true;
        }
        if (onMessagesChanged) {
            onMessagesChanged();
        }
    }
    if (onFoldersChanged) {
        onFoldersChanged();
    }
}

void AppState::createFolder(int64_t accountId, const std::string& fullPath)
{
    if (accountId <= 0 || fullPath.empty()) {
        return;
    }
    m_client.sendRequest("folder.create", JsonValue::object({
        {"account_id", JsonValue(accountId)},
        {"full_path", JsonValue(fullPath)},
    }), [this](const JsonValue&, const JsonValue& error) {
        if (error.isNull()) {
            refreshFolders();
        }
    });
}

void AppState::renameFolder(int64_t folderId, const std::string& newPath)
{
    if (folderId <= 0 || newPath.empty()) {
        return;
    }
    m_client.sendRequest("folder.rename", JsonValue::object({
        {"folder_id", JsonValue(folderId)},
        {"new_path", JsonValue(newPath)},
    }), [this](const JsonValue&, const JsonValue& error) {
        if (error.isNull()) {
            refreshFolders();
        }
    });
}

void AppState::deleteFolder(int64_t folderId)
{
    if (folderId <= 0) {
        return;
    }
    m_client.sendRequest("folder.delete", JsonValue::object({
        {"folder_id", JsonValue(folderId)},
    }), [this](const JsonValue&, const JsonValue& error) {
        if (error.isNull()) {
            refreshFolders();
        }
    });
}

void AppState::emptyFolder(int64_t folderId)
{
    if (folderId <= 0) {
        return;
    }
    m_client.sendRequest("folder.empty", JsonValue::object({
        {"folder_id", JsonValue(folderId)},
    }), [this, folderId](const JsonValue&, const JsonValue& error) {
        if (error.isNull()) {
            refreshFolders();
            if (m_activeFolderId == folderId) {
                loadMessages(folderId);
            }
        }
    });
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

void AppState::startOAuth(const std::string& provider,
                          const std::string& email,
                          std::function<void(const std::string& authUrl, const std::string& error)> onUrlReady,
                          std::function<void(bool success,
                                             const std::string& accessToken,
                                             const std::string& refreshToken,
                                             int64_t expiresAt,
                                             const std::string& error)> onCompleted)
{
    m_oauthCompletedCb = std::move(onCompleted);
    m_oauthSessionId.clear();

    JsonValue params = JsonValue::object({
        {"provider", JsonValue(provider.empty() ? std::string("google") : provider)},
        {"email", JsonValue(email)},
    });
    m_client.sendRequest("account.oauth_start", std::move(params),
                         [this, cb = std::move(onUrlReady)](const JsonValue& result, const JsonValue& error) {
                             if (!error.isNull()) {
                                 if (cb) {
                                     cb({}, error["message"].toString("OAuth start failed"));
                                 }
                                 return;
                             }
                             m_oauthSessionId = result["session_id"].toString();
                             if (cb) {
                                 cb(result["auth_url"].toString(), {});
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
        if (state == "idle") {
            refreshFolders();
            if (m_activeFolderId > 0) {
                loadMessages(m_activeFolderId);
            } else if (!m_activeFolderRole.empty()) {
                loadMessagesByRole(m_activeFolderRole);
            }
        }
        return;
    }

    if (method == "folder.updated") {
        const int64_t folderId = params["folder_id"].toInt();
        const int unread = static_cast<int>(params["unread_count"].toInt());
        const int total = static_cast<int>(params["total_count"].toInt());
        bool found = false;
        for (auto& folder : m_folders) {
            if (folder.id == folderId) {
                folder.unreadCount = unread;
                folder.totalCount = total;
                found = true;
            }
        }
        if (!found) {
            refreshFolders();
            return;
        }
        if (onFoldersChanged) {
            onFoldersChanged();
        }
        return;
    }

    if (method == "message.new") {
        const int64_t accountId = params["account_id"].toInt();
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
        bool isInitialHeaderSync = false;
        for (const auto& acc : m_accounts) {
            if (acc.id == accountId && acc.syncState == "syncing_headers") {
                isInitialHeaderSync = true;
                break;
            }
        }
        if (!isInitialHeaderSync && onNewMessageNotification && !summaries.empty() && summaries.size() <= 3) {
            onNewMessageNotification(parseSummary(summaries.front()));
        }
        return;
    }

    if (method == "search.results_appended") {
        const int searchId = static_cast<int>(params["search_id"].toInt());
        if (searchId == m_activeSearchId) {
            const auto& arr = params.contains("messages") ? params["messages"].toArray()
                                                          : params["summaries"].toArray();
            for (const auto& entry : arr) {
                m_messages.push_back(parseSummary(entry));
            }
            if (onMessagesChanged) {
                onMessagesChanged();
            }
        }
        return;
    }

    if (method == "oauth.completed") {
        const std::string sid = params["session_id"].toString();
        std::cerr << "[AppState] oauth.completed sid=" << sid
                  << " expected=" << m_oauthSessionId
                  << " success=" << params["success"].toBool() << '\n';
        if (!m_oauthSessionId.empty() && sid != m_oauthSessionId) {
            return;
        }
        m_oauthSessionId.clear();
        if (m_oauthCompletedCb) {
            auto cb = std::move(m_oauthCompletedCb);
            m_oauthCompletedCb = nullptr;
            cb(params["success"].toBool(),
               params["access_token"].toString(),
               params["refresh_token"].toString(),
               params["expires_at"].toInt(),
               params["error"].toString());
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
        if (m_activeMessage.summary.id == msgId && msgId > 0) {
            openMessage(m_activeMessage.summary.accountId, msgId);
        }
    }
}

} // namespace pelliper::core
