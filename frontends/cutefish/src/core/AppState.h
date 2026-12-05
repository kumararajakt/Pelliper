#pragma once

#include "core/SettingsStore.h"
#include "core/UnixSocketClient.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace pelliper::core {

struct AccountInfo
{
    int64_t id = 0;
    std::string email;
    std::string displayName;
    std::string syncState = "idle";
    std::string syncDetail;
    bool enabled = true;
};

struct FolderInfo
{
    int64_t id = 0;
    int64_t accountId = 0;
    std::string accountEmail;
    std::string name;
    std::string fullPath;
    std::string delimiter = "/";
    std::string role;
    int unreadCount = 0;
    int totalCount = 0;
};

struct MessageSummary
{
    int64_t id = 0;
    int64_t accountId = 0;
    int64_t folderId = 0;
    std::string subject;
    std::string fromName;
    std::string fromAddr;
    std::string snippet;
    int64_t dateTs = 0;
    bool isRead = false;
    bool isStarred = false;
    bool bodySynced = false;
    int threadCount = 1;
};

struct ThreadMessage
{
    int64_t id = 0;
    std::string senderName;
    std::string senderAddress;
    std::string dateText;
    std::string snippet;
    std::string textPlain;
    std::string textHtml;
    bool bodySynced = false;
    bool isRead = true;
    bool expanded = false;
};

struct AttachmentInfo
{
    int64_t id = 0;
    std::string filename;
    std::string mimeType;
    int64_t size = 0;
    std::string contentId;
    bool isInline = false;
};

struct MessageDetail
{
    MessageSummary summary;
    std::string to;
    std::string cc;
    std::string textPlain;
    std::string textHtml;
    std::vector<AttachmentInfo> attachments;
    std::vector<ThreadMessage> threadMessages;
};

class AppState
{
public:
    explicit AppState(UnixSocketClient& client, SettingsStore& settings);

    void refreshAccounts();
    void refreshFolders();
    void loadMessages(int64_t folderId, int limit = 100, int offset = 0);
    void loadMessagesByRole(const std::string& folderRole, int limit = 100);
    void loadMoreMessages();
    void prefetchVisibleBodies(size_t firstRow, size_t lastRow);
    void openMessage(int64_t accountId, int64_t messageId);
    void searchMessages(const std::string& query, bool serverSearch = false);
    void setMessageFlags(int64_t accountId, int64_t messageId, const std::string& flag, bool value);
    void archiveMessage(int64_t messageId);
    void deleteMessage(int64_t accountId, int64_t messageId);
    void markFolderAsRead(int64_t folderId);
    void createFolder(int64_t accountId, const std::string& fullPath);
    void renameFolder(int64_t folderId, const std::string& newPath);
    void deleteFolder(int64_t folderId);
    void emptyFolder(int64_t folderId);
    void fetchAttachment(int64_t attachmentId,
                         std::function<void(const std::string& localPath, const std::string& error)> callback);

    void sendMessage(int64_t accountId,
                     const std::string& to,
                     const std::string& cc,
                     const std::string& subject,
                     const std::string& bodyText,
                     const std::vector<std::string>& attachmentPaths,
                     std::function<void(const std::string& error)> callback);
    void saveDraft(int64_t draftId,
                   int64_t accountId,
                   const std::string& to,
                   const std::string& cc,
                   const std::string& subject,
                   const std::string& bodyText,
                   std::function<void(int64_t draftId, const std::string& error)> callback);
    void autoconfigAccount(const std::string& email,
                           std::function<void(const cutefish::base::json::Value& result, const std::string& error)> callback);
    void startOAuth(const std::string& provider,
                    const std::string& email,
                    std::function<void(const std::string& authUrl, const std::string& error)> onUrlReady,
                    std::function<void(bool success,
                                       const std::string& accessToken,
                                       const std::string& refreshToken,
                                       int64_t expiresAt,
                                       const std::string& error)> onCompleted);
    void addAccount(cutefish::base::json::Value params,
                    std::function<void(const std::string& error)> callback);
    void removeAccount(int64_t accountId,
                       std::function<void(const std::string& error)> callback);

    const std::vector<AccountInfo>& accounts() const { return m_accounts; }
    const std::vector<FolderInfo>& folders() const { return m_folders; }
    const std::vector<MessageSummary>& messages() const { return m_messages; }
    const MessageDetail& activeMessage() const { return m_activeMessage; }

    std::function<void()> onAccountsChanged;
    std::function<void()> onFoldersChanged;
    std::function<void()> onMessagesChanged;
    std::function<void()> onActiveMessageChanged;
    std::function<void(const MessageSummary& msg)> onNewMessageNotification;

private:
    void handleNotification(std::string_view method, const cutefish::base::json::Value& params);

    UnixSocketClient& m_client;
    SettingsStore& m_settings;

    std::vector<AccountInfo> m_accounts;
    std::vector<FolderInfo> m_folders;
    std::vector<MessageSummary> m_messages;
    MessageDetail m_activeMessage;
    int64_t m_activeFolderId = 0;
    std::string m_activeFolderRole;
    std::string m_activeQuery;
    int m_currentLimit = 100;
    bool m_loadingMore = false;
    bool m_hasMore = true;
    int m_activeSearchId = 0;
    std::string m_oauthSessionId;
    std::function<void(bool, const std::string&, const std::string&, int64_t, const std::string&)> m_oauthCompletedCb;
};

} // namespace pelliper::core
