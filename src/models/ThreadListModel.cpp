#include "ThreadListModel.h"
#include "../ipc/DaemonClient.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QMap>

ThreadListModel::ThreadListModel(DaemonClient *client, QObject *parent)
    : QAbstractListModel(parent)
    , m_client(client)
{
    connect(m_client, &DaemonClient::responseReceived, this, &ThreadListModel::onResponse);
    connect(m_client, &DaemonClient::notificationReceived, this, &ThreadListModel::onNotification);
}

int ThreadListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant ThreadListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }
    const ThreadItem &it = m_items.at(index.row());
    switch (role) {
    case MessageIdRole: return it.messageId;
    case AccountIdRole: return it.accountId;
    case FolderIdRole: return it.folderId;
    case SenderNameRole: return it.senderName;
    case SenderEmailRole: return it.senderEmail;
    case SubjectRole: return it.subject;
    case SnippetRole: return it.snippet;
    case TimestampTextRole: return it.timestampText;
    case UnreadRole: return it.unread;
    case StarredRole: return it.starred;
    case HasAttachmentsRole: return it.hasAttachments;
    case BodySyncedRole: return it.bodySynced;
    case ThreadCountRole: return it.threadCount;
    case DateGroupRole: return formatDateGroup(it.dateTs);
    default: return {};
    }
}

QHash<int, QByteArray> ThreadListModel::roleNames() const
{
    return {
        { MessageIdRole, "messageId" },
        { AccountIdRole, "accountId" },
        { FolderIdRole, "folderId" },
        { SenderNameRole, "senderName" },
        { SenderEmailRole, "senderEmail" },
        { SubjectRole, "subject" },
        { SnippetRole, "snippet" },
        { TimestampTextRole, "timestampText" },
        { UnreadRole, "unread" },
        { StarredRole, "starred" },
        { HasAttachmentsRole, "hasAttachments" },
        { BodySyncedRole, "bodySynced" },
        { ThreadCountRole, "threadCount" },
        { DateGroupRole, "dateGroup" }
    };
}

void ThreadListModel::search(const QString &query, qint64 folderId, bool serverSearch, const QString &folderRole)
{
    m_lastQuery = query;
    m_lastFolderId = folderId;
    m_lastFolderRole = folderRole;
    m_currentLimit = 100;
    m_hasMore = true;
    m_loadingMore = false;
    ++m_activeSearchId;
    const bool wantServer = serverSearch && !query.trimmed().isEmpty();
    if (m_searchingServer != wantServer) {
        m_searchingServer = wantServer;
        Q_EMIT searchingServerChanged();
    }

    QJsonObject params;
    if (folderId > 0) {
        params.insert(QStringLiteral("folder_id"), folderId);
    } else if (!folderRole.isEmpty()) {
        params.insert(QStringLiteral("folder_role"), folderRole);
    }
    params.insert(QStringLiteral("query"), query);
    params.insert(QStringLiteral("limit"), m_currentLimit);
    params.insert(QStringLiteral("server_search"), wantServer);
    params.insert(QStringLiteral("search_id"), m_activeSearchId);
    m_searchReqId = m_client->sendRequest(QStringLiteral("message.search"), params);
}

void ThreadListModel::loadMore()
{
    if (!m_hasMore || m_loadingMore || m_searchReqId != -1) {
        return;
    }
    m_loadingMore = true;
    m_currentLimit += 100;

    QJsonObject params;
    if (m_lastFolderId > 0) {
        params.insert(QStringLiteral("folder_id"), m_lastFolderId);
    } else if (!m_lastFolderRole.isEmpty()) {
        params.insert(QStringLiteral("folder_role"), m_lastFolderRole);
    }
    params.insert(QStringLiteral("query"), m_lastQuery);
    params.insert(QStringLiteral("limit"), m_currentLimit);
    params.insert(QStringLiteral("server_search"), false);
    params.insert(QStringLiteral("search_id"), m_activeSearchId);
    m_searchReqId = m_client->sendRequest(QStringLiteral("message.search"), params);
}

void ThreadListModel::setSortOrder(const QString &sortOrder)
{
    if (m_sortOrder == sortOrder) {
        return;
    }
    m_sortOrder = sortOrder;
    if (m_items.isEmpty()) {
        return;
    }
    beginResetModel();
    std::sort(m_items.begin(), m_items.end(), [this](const ThreadItem &a, const ThreadItem &b) {
        if (m_sortOrder == QStringLiteral("oldest")) {
            return a.dateTs < b.dateTs;
        }
        if (m_sortOrder == QStringLiteral("largest")) {
            return a.sizeBytes > b.sizeBytes;
        }
        if (m_sortOrder == QStringLiteral("smallest")) {
            return a.sizeBytes < b.sizeBytes;
        }
        return a.dateTs > b.dateTs;
    });
    endResetModel();
}

void ThreadListModel::setClockFormat(const QString &clockFormat)
{
    const bool use24 = (clockFormat == QStringLiteral("24h"));
    if (m_use24Hour == use24) {
        return;
    }
    m_use24Hour = use24;
    if (m_items.isEmpty()) {
        return;
    }
    for (ThreadItem &it : m_items) {
        it.timestampText = formatTimestamp(it.dateTs, m_use24Hour);
    }
    Q_EMIT dataChanged(index(0), index(m_items.size() - 1), { TimestampTextRole });
}

void ThreadListModel::requestBody(qint64 accountId, qint64 messageId)
{
    QJsonObject params;
    params.insert(QStringLiteral("account_id"), accountId);
    params.insert(QStringLiteral("message_id"), messageId);
    m_client->sendRequest(QStringLiteral("message.get"), params);
}

void ThreadListModel::prefetchRange(int firstRow, int lastRow)
{
    if (m_items.isEmpty()) {
        return;
    }
    const int start = qMax(0, firstRow);
    const int end = qMin(m_items.size() - 1, lastRow + 20);
    QMap<qint64, QJsonArray> byAccount;
    for (int i = start; i <= end; ++i) {
        const ThreadItem &it = m_items.at(i);
        if (!it.bodySynced && it.messageId > 0) {
            byAccount[it.accountId].append(it.messageId);
        }
    }
    for (auto it = byAccount.cbegin(); it != byAccount.cend(); ++it) {
        QJsonObject params;
        params.insert(QStringLiteral("account_id"), it.key());
        params.insert(QStringLiteral("message_ids"), it.value());
        m_client->sendRequest(QStringLiteral("message.prefetch_bodies"), params);
    }
}

void ThreadListModel::removeMessageOptimistic(qint64 messageId)
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i].messageId == messageId) {
            beginRemoveRows(QModelIndex(), i, i);
            m_items.removeAt(i);
            endRemoveRows();
            Q_EMIT messageRemovedAt(messageId, i);
            break;
        }
    }
}

QVariantMap ThreadListModel::messageAt(int row) const
{
    if (row < 0 || row >= m_items.size()) {
        return {};
    }
    const ThreadItem &it = m_items.at(row);
    return {
        { QStringLiteral("messageId"), it.messageId },
        { QStringLiteral("accountId"), it.accountId },
        { QStringLiteral("senderName"), it.senderName },
        { QStringLiteral("subject"), it.subject },
        { QStringLiteral("snippet"), it.snippet },
        { QStringLiteral("unread"), it.unread },
        { QStringLiteral("starred"), it.starred }
    };
}

void ThreadListModel::updateFlagsOptimistic(qint64 messageId, bool unread, bool starred)
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i].messageId == messageId) {
            m_items[i].unread = unread;
            m_items[i].starred = starred;
            const QModelIndex idx = index(i);
            Q_EMIT dataChanged(idx, idx, { UnreadRole, StarredRole });
            break;
        }
    }
}

void ThreadListModel::onResponse(int id, const QJsonObject &result, const QJsonObject &error)
{
    if (id != m_searchReqId) {
        return;
    }
    m_searchReqId = -1;
    const bool wasLoadingMore = m_loadingMore;
    m_loadingMore = false;
    if (!error.isEmpty()) {
        return;
    }

    const QJsonArray arr = result.value(QStringLiteral("messages")).toArray();
    m_hasMore = (arr.size() >= m_currentLimit);

    auto makeItem = [this](const QJsonObject &m) {
        const int flags = m.value(QStringLiteral("flags_bitmask")).toInt();
        return ThreadItem{
            m.value(QStringLiteral("id")).toInteger(),
            m.value(QStringLiteral("account_id")).toInteger(),
            m.value(QStringLiteral("folder_id")).toInteger(),
            extractSender(m.value(QStringLiteral("from_json")).toString()),
            extractEmail(m.value(QStringLiteral("from_json")).toString()),
            m.value(QStringLiteral("subject")).toString(),
            m.value(QStringLiteral("snippet")).toString(),
            formatTimestamp(m.value(QStringLiteral("date_ts")).toInteger(), m_use24Hour),
            m.value(QStringLiteral("date_ts")).toInteger(),
            m.value(QStringLiteral("size_bytes")).toInteger(),
            (flags & 1) == 0,
            (flags & 2) != 0,
            m.value(QStringLiteral("has_attachments")).toBool(),
            m.value(QStringLiteral("body_synced")).toBool(),
            qMax(1, m.value(QStringLiteral("thread_count")).toInt(1))
        };
    };

    if (wasLoadingMore && arr.size() > m_items.size()) {
        const int startRow = m_items.size();
        beginInsertRows(QModelIndex(), startRow, arr.size() - 1);
        m_items.reserve(arr.size());
        for (int i = startRow; i < arr.size(); ++i) {
            m_items.append(makeItem(arr.at(i).toObject()));
        }
        endInsertRows();
        return;
    }

    beginResetModel();
    m_items.clear();
    m_items.reserve(arr.size());
    for (const auto &v : arr) {
        m_items.append(makeItem(v.toObject()));
    }
    endResetModel();
}

void ThreadListModel::onNotification(const QString &method, const QJsonObject &params)
{
    if (method == QStringLiteral("message.body_ready")) {
        const qint64 mid = params.value(QStringLiteral("message_id")).toInteger();
        const QString snippet = params.value(QStringLiteral("snippet")).toString();
        for (int i = 0; i < m_items.size(); ++i) {
            if (m_items[i].messageId == mid) {
                m_items[i].snippet = snippet;
                m_items[i].bodySynced = true;
                const QModelIndex idx = index(i);
                Q_EMIT dataChanged(idx, idx, { SnippetRole, BodySyncedRole });
                break;
            }
        }
    } else if (method == QStringLiteral("search.results_appended")) {
        const qint64 sid = params.value(QStringLiteral("search_id")).toInteger();
        if (sid != m_activeSearchId) {
            return;
        }
        const QJsonArray arr = params.value(QStringLiteral("messages")).toArray();
        if (!arr.isEmpty()) {
            const int startRow = m_items.size();
            beginInsertRows(QModelIndex(), startRow, startRow + arr.size() - 1);
            for (const auto &v : arr) {
                const QJsonObject m = v.toObject();
                const int flags = m.value(QStringLiteral("flags_bitmask")).toInt();
                m_items.append(ThreadItem{
                    m.value(QStringLiteral("id")).toInteger(),
                    m.value(QStringLiteral("account_id")).toInteger(),
                    m.value(QStringLiteral("folder_id")).toInteger(),
                    extractSender(m.value(QStringLiteral("from_json")).toString()),
                    extractEmail(m.value(QStringLiteral("from_json")).toString()),
                    m.value(QStringLiteral("subject")).toString(),
                    m.value(QStringLiteral("snippet")).toString(),
                    formatTimestamp(m.value(QStringLiteral("date_ts")).toInteger(), m_use24Hour),
                    m.value(QStringLiteral("date_ts")).toInteger(),
                    m.value(QStringLiteral("size_bytes")).toInteger(),
                    (flags & 1) == 0,
                    (flags & 2) != 0,
                    m.value(QStringLiteral("has_attachments")).toBool(),
                    m.value(QStringLiteral("body_synced")).toBool(),
                    qMax(1, m.value(QStringLiteral("thread_count")).toInt(1))
                });
            }
            endInsertRows();
        }
        if (params.value(QStringLiteral("done")).toBool() && m_searchingServer) {
            m_searchingServer = false;
            Q_EMIT searchingServerChanged();
        }
    } else if (method == QStringLiteral("sync.state_changed")) {
        const QString st = params.value(QStringLiteral("state")).toString();
        const bool nowSyncing = (st == QStringLiteral("syncing_headers") || st == QStringLiteral("syncing_bodies"));
        if (m_syncing != nowSyncing) {
            m_syncing = nowSyncing;
            Q_EMIT syncingChanged();
        }
    } else if (method == QStringLiteral("message.new")) {
        if (m_lastQuery.trimmed().isEmpty()) {
            search(m_lastQuery, m_lastFolderId, false, m_lastFolderRole);
        }
    }
}

QString ThreadListModel::formatTimestamp(qint64 epochSecs, bool use24Hour)
{
    if (epochSecs <= 0) {
        return {};
    }
    const QDateTime dt = QDateTime::fromSecsSinceEpoch(epochSecs);
    if (dt.date() == QDate::currentDate()) {
        return dt.toString(use24Hour ? QStringLiteral("HH:mm") : QStringLiteral("h:mm AP"));
    }
    return dt.toString(QStringLiteral("MMM d"));
}

QString ThreadListModel::formatDateGroup(qint64 epochSecs)
{
    if (epochSecs <= 0) {
        return QStringLiteral("Earlier");
    }
    const QDate msgDate = QDateTime::fromSecsSinceEpoch(epochSecs).date();
    const QDate today = QDate::currentDate();
    const qint64 daysAgo = msgDate.daysTo(today);
    if (daysAgo <= 0) {
        return QStringLiteral("Today");
    }
    if (daysAgo == 1) {
        return QStringLiteral("Yesterday");
    }
    if (daysAgo <= 7) {
        return QStringLiteral("This week");
    }
    if (daysAgo <= 14) {
        return QStringLiteral("Last week");
    }
    if (msgDate.year() == today.year() && msgDate.month() == today.month()) {
        return QStringLiteral("This month");
    }
    const QDate lastMonth = today.addMonths(-1);
    if (msgDate.year() == lastMonth.year() && msgDate.month() == lastMonth.month()) {
        return QStringLiteral("Last month");
    }
    return QStringLiteral("Earlier");
}

QString ThreadListModel::extractSender(const QString &fromJson)
{
    const QJsonDocument doc = QJsonDocument::fromJson(fromJson.toUtf8());
    if (doc.isArray() && !doc.array().isEmpty()) {
        const QJsonObject first = doc.array().first().toObject();
        const QString name = first.value(QStringLiteral("name")).toString();
        if (!name.isEmpty()) {
            return name;
        }
        return first.value(QStringLiteral("address")).toString();
    }
    return fromJson.isEmpty() ? QStringLiteral("Unknown") : fromJson;
}

QString ThreadListModel::extractEmail(const QString &fromJson)
{
    const QJsonDocument doc = QJsonDocument::fromJson(fromJson.toUtf8());
    if (doc.isArray() && !doc.array().isEmpty()) {
        return doc.array().first().toObject().value(QStringLiteral("address")).toString().trimmed();
    }
    return {};
}
