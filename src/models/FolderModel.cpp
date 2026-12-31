#include "FolderModel.h"
#include "../ipc/DaemonClient.h"

#include <QByteArray>
#include <QMap>
#include <QSettings>

FolderModel::FolderModel(DaemonClient *client, QObject *parent)
    : QAbstractListModel(parent)
    , m_client(client)
{
    QSettings settings;
    const QStringList saved = settings.value(QStringLiteral("ui/collapsedFolders")).toStringList();
    m_collapsedKeys = QSet<QString>(saved.cbegin(), saved.cend());

    connect(m_client, &DaemonClient::responseReceived, this, &FolderModel::onResponse);
    connect(m_client, &DaemonClient::notificationReceived, this, &FolderModel::onNotification);
    connect(m_client, &DaemonClient::connectedChanged, this, [this]() {
        if (m_client->isConnected()) {
            refresh();
        }
    });
}

int FolderModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant FolderModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }
    const FolderItem &it = m_items.at(index.row());
    switch (role) {
    case IdRole: return it.id;
    case AccountIdRole: return it.accountId;
    case NameRole: return it.name;
    case RoleTypeRole: return it.role;
    case IconNameRole: return it.iconName;
    case UnreadCountRole: return it.unreadCount;
    case IsHeaderRole: return it.isHeader;
    case IsUnifiedRole: return it.isUnified;
    case DepthRole: return it.depth;
    case HasChildrenRole: return it.hasChildren;
    case ExpandedRole: return it.expanded;
    case CollapseKeyRole: return it.collapseKey;
    case FullPathRole: return it.fullPath;
    default: return {};
    }
}

QHash<int, QByteArray> FolderModel::roleNames() const
{
    return {
        { IdRole, "folderId" },
        { AccountIdRole, "accountId" },
        { NameRole, "name" },
        { RoleTypeRole, "folderRole" },
        { IconNameRole, "iconName" },
        { UnreadCountRole, "unreadCount" },
        { IsHeaderRole, "isHeader" },
        { IsUnifiedRole, "isUnified" },
        { DepthRole, "depth" },
        { HasChildrenRole, "hasChildren" },
        { ExpandedRole, "expanded" },
        { CollapseKeyRole, "collapseKey" },
        { FullPathRole, "fullPath" }
    };
}

void FolderModel::setFolderMode(const QString &mode)
{
    const QString normalized = (mode == QStringLiteral("all")) ? QStringLiteral("all") : QStringLiteral("unified");
    if (m_folderMode == normalized) {
        return;
    }
    m_folderMode = normalized;
    Q_EMIT folderModeChanged();
    rebuildProjection();
}

void FolderModel::refresh()
{
    m_listReqId = m_client->sendRequest(QStringLiteral("folder.list"));
}

void FolderModel::syncNow(qint64 accountId)
{
    QJsonObject params;
    if (accountId > 0) {
        params.insert(QStringLiteral("account_id"), accountId);
    }
    m_client->sendRequest(QStringLiteral("account.sync_now"), params);
    refresh();
}

void FolderModel::markFolderRead(qint64 folderId)
{
    if (folderId <= 0) {
        return;
    }
    QJsonObject params;
    params.insert(QStringLiteral("folder_id"), folderId);
    m_client->sendRequest(QStringLiteral("folder.mark_all_read"), params);
}

void FolderModel::createFolder(qint64 accountId, const QString &fullPath)
{
    if (accountId <= 0 || fullPath.trimmed().isEmpty()) {
        return;
    }
    QJsonObject params;
    params.insert(QStringLiteral("account_id"), accountId);
    params.insert(QStringLiteral("full_path"), fullPath.trimmed());
    m_client->sendRequest(QStringLiteral("folder.create"), params);
}

void FolderModel::renameFolder(qint64 folderId, const QString &newPath)
{
    if (folderId <= 0 || newPath.trimmed().isEmpty()) {
        return;
    }
    QJsonObject params;
    params.insert(QStringLiteral("folder_id"), folderId);
    params.insert(QStringLiteral("new_path"), newPath.trimmed());
    m_client->sendRequest(QStringLiteral("folder.rename"), params);
}

void FolderModel::deleteFolder(qint64 folderId)
{
    if (folderId <= 0) {
        return;
    }
    QJsonObject params;
    params.insert(QStringLiteral("folder_id"), folderId);
    m_client->sendRequest(QStringLiteral("folder.delete"), params);
}

void FolderModel::emptyFolder(qint64 folderId)
{
    if (folderId <= 0) {
        return;
    }
    QJsonObject params;
    params.insert(QStringLiteral("folder_id"), folderId);
    m_client->sendRequest(QStringLiteral("folder.empty"), params);
}

void FolderModel::toggleCollapsed(const QString &key)
{
    if (m_collapsedKeys.contains(key)) {
        m_collapsedKeys.remove(key);
    } else {
        m_collapsedKeys.insert(key);
    }
    QSettings settings;
    settings.setValue(QStringLiteral("ui/collapsedFolders"), QStringList(m_collapsedKeys.cbegin(), m_collapsedKeys.cend()));
    rebuildProjection();
}

int FolderModel::totalCountFor(qint64 folderId, const QString &folderRole) const
{
    int total = 0;
    for (const auto &v : m_rawFolders) {
        const QJsonObject f = v.toObject();
        if (folderId > 0) {
            if (f.value(QStringLiteral("id")).toInteger() == folderId) {
                return f.value(QStringLiteral("total_count")).toInt();
            }
        } else if (!folderRole.isEmpty() && f.value(QStringLiteral("role")).toString() == folderRole) {
            total += f.value(QStringLiteral("total_count")).toInt();
        }
    }
    return total;
}

QString FolderModel::decodeImapUtf7(const QString &input)
{
    if (!input.contains(QLatin1Char('&'))) {
        return input;
    }

    QString out;
    out.reserve(input.size());
    const qsizetype len = input.size();
    qsizetype i = 0;

    while (i < len) {
        if (input.at(i) != QLatin1Char('&')) {
            out.append(input.at(i++));
            continue;
        }
        const qsizetype dash = input.indexOf(QLatin1Char('-'), i + 1);
        if (dash < 0) {
            out.append(input.mid(i));
            break;
        }
        if (dash == i + 1) {
            out.append(QLatin1Char('&'));
            i = dash + 1;
            continue;
        }

        const QStringView encoded = QStringView(input).mid(i + 1, dash - i - 1);
        bool validChars = true;
        QByteArray b64;
        b64.reserve(encoded.size() + 3);
        for (const QChar ch : encoded) {
            const ushort u = ch.unicode();
            if ((u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z')
                || (u >= '0' && u <= '9') || u == '+') {
                b64.append(static_cast<char>(u));
            } else if (u == ',') {
                b64.append('/');
            } else {
                validChars = false;
                break;
            }
        }

        if (!validChars || b64.size() < 2) {
            out.append(input.mid(i, dash - i + 1));
            i = dash + 1;
            continue;
        }

        while (b64.size() % 4 != 0) {
            b64.append('=');
        }
        const QByteArray bytes = QByteArray::fromBase64(b64);
        if (bytes.size() < 2 || (bytes.size() % 2) != 0) {
            out.append(input.mid(i, dash - i + 1));
            i = dash + 1;
            continue;
        }

        QString decoded;
        decoded.reserve(bytes.size() / 2);
        for (qsizetype b = 0; b + 1 < bytes.size(); b += 2) {
            const ushort codeUnit = (static_cast<uchar>(bytes.at(b)) << 8)
                | static_cast<uchar>(bytes.at(b + 1));
            decoded.append(QChar(codeUnit));
        }
        out.append(decoded);
        i = dash + 1;
    }

    return out;
}

QString FolderModel::folderNameFor(qint64 folderId, const QString &folderRole) const
{
    if (folderId > 0) {
        for (const auto &v : m_rawFolders) {
            const QJsonObject f = v.toObject();
            if (f.value(QStringLiteral("id")).toInteger() == folderId) {
                return decodeImapUtf7(f.value(QStringLiteral("name")).toString());
            }
        }
    }
    if (folderRole == QStringLiteral("inbox")) return QStringLiteral("Inbox");
    if (folderRole == QStringLiteral("important")) return QStringLiteral("Starred");
    if (folderRole == QStringLiteral("drafts")) return QStringLiteral("Drafts");
    if (folderRole == QStringLiteral("sent")) return QStringLiteral("Sent");
    if (folderRole == QStringLiteral("archive")) return QStringLiteral("Archive");
    if (folderRole == QStringLiteral("spam")) return QStringLiteral("Spam");
    if (folderRole == QStringLiteral("trash")) return QStringLiteral("Trash");
    return folderRole;
}

void FolderModel::onResponse(int id, const QJsonObject &result, const QJsonObject &error)
{
    if (id == m_listReqId) {
        m_listReqId = -1;
        if (error.isEmpty()) {
            m_rawFolders = result.value(QStringLiteral("folders")).toArray();
            rebuildProjection();
        }
    }
}

void FolderModel::onNotification(const QString &method, const QJsonObject &params)
{
    if (method == QStringLiteral("folder.updated")) {
        const qint64 fid = params.value(QStringLiteral("folder_id")).toInteger();
        const int unread = params.value(QStringLiteral("unread_count")).toInt();
        const int total = params.value(QStringLiteral("total_count")).toInt(-1);
        bool found = false;
        for (int i = 0; i < m_rawFolders.size(); ++i) {
            QJsonObject obj = m_rawFolders.at(i).toObject();
            if (obj.value(QStringLiteral("id")).toInteger() == fid) {
                obj.insert(QStringLiteral("unread_count"), unread);
                if (total >= 0) {
                    obj.insert(QStringLiteral("total_count"), total);
                }
                m_rawFolders.replace(i, obj);
                found = true;
                break;
            }
        }
        if (found) {
            rebuildProjection();
        } else {
            refresh();
        }
    }
}

QString FolderModel::iconForRole(const QString &role)
{
    if (role == QStringLiteral("inbox")) return QStringLiteral("mail-folder-inbox");
    if (role == QStringLiteral("sent")) return QStringLiteral("mail-folder-sent");
    if (role == QStringLiteral("drafts")) return QStringLiteral("document-edit");
    if (role == QStringLiteral("important")) return QStringLiteral("starred-symbolic");
    if (role == QStringLiteral("archive")) return QStringLiteral("folder-archive");
    if (role == QStringLiteral("spam")) return QStringLiteral("mail-mark-junk");
    if (role == QStringLiteral("trash")) return QStringLiteral("user-trash");
    return QStringLiteral("folder");
}

void FolderModel::rebuildProjection()
{
    beginResetModel();
    m_items.clear();

    const QStringList specialOrder = {
        QStringLiteral("inbox"),
        QStringLiteral("important"),
        QStringLiteral("drafts"),
        QStringLiteral("sent"),
        QStringLiteral("archive"),
        QStringLiteral("spam"),
        QStringLiteral("trash")
    };
    const QMap<QString, QString> specialNames = {
        { QStringLiteral("inbox"), QStringLiteral("Inbox") },
        { QStringLiteral("important"), QStringLiteral("Starred") },
        { QStringLiteral("drafts"), QStringLiteral("Drafts") },
        { QStringLiteral("sent"), QStringLiteral("Sent") },
        { QStringLiteral("archive"), QStringLiteral("Archive") },
        { QStringLiteral("spam"), QStringLiteral("Spam") },
        { QStringLiteral("trash"), QStringLiteral("Trash") }
    };

    auto effectiveGmailPath = [](const QString &fp) -> QString {
        if (fp.startsWith(QStringLiteral("[Gmail]/"), Qt::CaseInsensitive)) {
            return fp.mid(8);
        }
        if (fp.startsWith(QStringLiteral("[Google Mail]/"), Qt::CaseInsensitive)) {
            return fp.mid(14);
        }
        return fp;
    };
    auto isGmailContainer = [](const QString &fp) -> bool {
        return fp.compare(QStringLiteral("[Gmail]"), Qt::CaseInsensitive) == 0
            || fp.compare(QStringLiteral("[Google Mail]"), Qt::CaseInsensitive) == 0;
    };
    auto isKeyExpanded = [this](const QString &key) -> bool {
        // Keys prefixed with "uexp:" default to collapsed; all others default to expanded.
        if (key.startsWith(QStringLiteral("uexp:"))) {
            return m_collapsedKeys.contains(key);
        }
        return !m_collapsedKeys.contains(key);
    };

    struct RawFolderEntry {
        qint64 id = 0;
        qint64 accountId = 0;
        QString accountEmail;
        QString name;
        QString fullPath;
        QString effectivePath;
        QString delimiter;
        QString role;
        int unreadCount = 0;
    };

    QVector<RawFolderEntry> allEntries;
    allEntries.reserve(m_rawFolders.size());
    QMap<qint64, QString> accountEmails;

    for (const auto &v : m_rawFolders) {
        const QJsonObject f = v.toObject();
        const QString fp = f.value(QStringLiteral("full_path")).toString();
        if (isGmailContainer(fp)) {
            continue;
        }
        const qint64 aid = f.value(QStringLiteral("account_id")).toInteger();
        const QString email = f.value(QStringLiteral("account_email")).toString();
        accountEmails.insert(aid, email);
        const QString delim = f.value(QStringLiteral("delimiter")).toString(QStringLiteral("/"));
        allEntries.append(RawFolderEntry{
            f.value(QStringLiteral("id")).toInteger(),
            aid,
            email,
            decodeImapUtf7(f.value(QStringLiteral("name")).toString()),
            fp,
            effectiveGmailPath(fp),
            delim.isEmpty() ? QStringLiteral("/") : delim,
            f.value(QStringLiteral("role")).toString(),
            f.value(QStringLiteral("unread_count")).toInt()
        });
    }

    const bool unifiedMode = (m_folderMode == QStringLiteral("unified"));

    // Helper to append a sorted hierarchical list of folder items with collapse/expand support.
    auto appendTreeItems = [this, &isKeyExpanded](const QVector<FolderItem> &sortedItems,
                                                  const QVector<QString> &effectivePaths,
                                                  const QVector<QString> &delimiters) {
        QString collapsedPrefix;
        for (int i = 0; i < sortedItems.size(); ++i) {
            FolderItem item = sortedItems[i];
            if (!collapsedPrefix.isEmpty() && effectivePaths[i].startsWith(collapsedPrefix, Qt::CaseInsensitive)) {
                continue;
            }
            collapsedPrefix.clear();
            const QString delim = delimiters[i];
            const QString childPrefix = effectivePaths[i] + delim;
            item.hasChildren = (i + 1 < sortedItems.size())
                && effectivePaths[i + 1].startsWith(childPrefix, Qt::CaseInsensitive);
            item.expanded = isKeyExpanded(item.collapseKey);
            if (item.hasChildren && !item.expanded) {
                collapsedPrefix = childPrefix;
            }
            m_items.append(item);
        }
    };

    // Track folder IDs claimed under Unified special folders (the special folders themselves
    // and any subfolders nested beneath them, e.g. Trash/Indeed, [Gmail]/Trash/Naukri).
    QSet<qint64> claimedInUnified;

    if (unifiedMode && !m_rawFolders.isEmpty()) {
        // 1. Gather per-account special folders by role.
        QMap<QString, QVector<RawFolderEntry>> specialByRole;
        QMap<qint64, QVector<RawFolderEntry>> specialsByAccount;
        QMap<QString, int> unifiedUnread;

        for (const auto &e : allEntries) {
            if (specialNames.contains(e.role)) {
                specialByRole[e.role].append(e);
                specialsByAccount[e.accountId].append(e);
                unifiedUnread[e.role] += e.unreadCount;
                claimedInUnified.insert(e.id);
            }
        }
        // Sort each account's special prefixes longest-first so most specific parent matches first.
        for (auto it = specialsByAccount.begin(); it != specialsByAccount.end(); ++it) {
            std::sort(it.value().begin(), it.value().end(), [](const RawFolderEntry &a, const RawFolderEntry &b) {
                return a.effectivePath.size() > b.effectivePath.size();
            });
        }

        // 2. Attach subfolders of special folders (e.g., [Gmail]/Trash/Indeed or Trash/Indeed)
        //    to their parent (role, accountId) inside the Unified tree.
        struct SubfolderEntry {
            RawFolderEntry raw;
            int relDepth = 0;
        };
        QMap<QString, QMap<qint64, QVector<SubfolderEntry>>> roleAccountSubfolders;

        for (const auto &e : allEntries) {
            if (specialNames.contains(e.role)) {
                continue;
            }
            const auto accSpecials = specialsByAccount.value(e.accountId);
            for (const auto &sp : accSpecials) {
                const QString rawPrefix = sp.fullPath + sp.delimiter;
                const QString effPrefix = sp.effectivePath + sp.delimiter;
                const QString namePrefix = specialNames.value(sp.role) + sp.delimiter;
                QString relPath;
                if (e.fullPath.startsWith(rawPrefix, Qt::CaseInsensitive)) {
                    relPath = e.fullPath.mid(rawPrefix.size());
                } else if (e.effectivePath.startsWith(effPrefix, Qt::CaseInsensitive)) {
                    relPath = e.effectivePath.mid(effPrefix.size());
                } else if (!namePrefix.isEmpty() && e.effectivePath.startsWith(namePrefix, Qt::CaseInsensitive)) {
                    relPath = e.effectivePath.mid(namePrefix.size());
                }
                if (!relPath.isEmpty()) {
                    const int relDepth = qMax(0, static_cast<int>(relPath.split(e.delimiter, Qt::SkipEmptyParts).size()) - 1);
                    roleAccountSubfolders[sp.role][e.accountId].append(SubfolderEntry{ e, relDepth });
                    claimedInUnified.insert(e.id);
                    break;
                }
            }
        }

        // 3. Emit Thunderbird-style Unified section.
        const QString unifiedKey = QStringLiteral("unified");
        const bool unifiedExpanded = isKeyExpanded(unifiedKey);
        m_items.append(FolderItem{
            0, 0, QStringLiteral("Unified"), QString(), unifiedKey, QString(), QString(), 0, 0, true, unifiedExpanded, true, true
        });

        if (unifiedExpanded) {
            for (const QString &r : specialOrder) {
                QVector<RawFolderEntry> roleFolders = specialByRole.value(r);
                std::sort(roleFolders.begin(), roleFolders.end(), [](const RawFolderEntry &a, const RawFolderEntry &b) {
                    return a.accountEmail.compare(b.accountEmail, Qt::CaseInsensitive) < 0;
                });

                const auto &subByAcc = roleAccountSubfolders[r];
                bool hasSubfolders = false;
                for (auto it = subByAcc.cbegin(); it != subByAcc.cend(); ++it) {
                    if (!it.value().isEmpty()) {
                        hasSubfolders = true;
                        break;
                    }
                }
                const bool showPerAccountRows = roleFolders.size() > 1;
                const bool hasChildren = showPerAccountRows || hasSubfolders;

                // Default expanded if this unified folder contains custom subfolders (like Trash/Indeed),
                // otherwise default collapsed for multi-account per-account breakdown (Thunderbird style).
                const QString roleKey = hasSubfolders
                    ? QStringLiteral("unified:%1").arg(r)
                    : QStringLiteral("uexp:%1").arg(r);
                const bool roleExpanded = hasChildren ? isKeyExpanded(roleKey) : true;

                m_items.append(FolderItem{
                    0, 0, specialNames.value(r), QString(), roleKey, r, iconForRole(r),
                    unifiedUnread.value(r, 0), 0, hasChildren, roleExpanded, false, true
                });

                if (!hasChildren || !roleExpanded) {
                    continue;
                }

                for (const auto &rf : roleFolders) {
                    QVector<SubfolderEntry> subs = subByAcc.value(rf.accountId);
                    std::sort(subs.begin(), subs.end(), [](const SubfolderEntry &a, const SubfolderEntry &b) {
                        return a.raw.effectivePath.compare(b.raw.effectivePath, Qt::CaseInsensitive) < 0;
                    });

                    int subBaseDepth = 1;
                    bool showSubs = true;

                    if (showPerAccountRows) {
                        const QString accRoleKey = QStringLiteral("unified:%1:%2").arg(r).arg(rf.accountId);
                        const bool accHasChildren = !subs.isEmpty();
                        const bool accRoleExpanded = accHasChildren ? isKeyExpanded(accRoleKey) : true;
                        const QString accLabel = rf.accountEmail.isEmpty()
                            ? QStringLiteral("Account %1").arg(rf.accountId)
                            : rf.accountEmail;
                        m_items.append(FolderItem{
                            rf.id, rf.accountId, accLabel, rf.fullPath, accRoleKey,
                            rf.role, iconForRole(rf.role), rf.unreadCount,
                            1, accHasChildren, accRoleExpanded, false, false
                        });
                        subBaseDepth = 2;
                        showSubs = accRoleExpanded;
                    }

                    if (showSubs && !subs.isEmpty()) {
                        QVector<FolderItem> subItems;
                        QVector<QString> subEffPaths;
                        QVector<QString> subDelims;
                        subItems.reserve(subs.size());
                        subEffPaths.reserve(subs.size());
                        subDelims.reserve(subs.size());
                        for (const auto &sub : subs) {
                            subItems.append(FolderItem{
                                sub.raw.id,
                                sub.raw.accountId,
                                sub.raw.name,
                                sub.raw.fullPath,
                                QStringLiteral("folder:%1:%2").arg(sub.raw.accountId).arg(sub.raw.fullPath),
                                sub.raw.role,
                                iconForRole(sub.raw.role),
                                sub.raw.unreadCount,
                                subBaseDepth + sub.relDepth,
                                false,
                                true,
                                false,
                                false
                            });
                            subEffPaths.append(sub.raw.effectivePath);
                            subDelims.append(sub.raw.delimiter);
                        }
                        appendTreeItems(subItems, subEffPaths, subDelims);
                    }
                }
            }
        }
    }

    // 4. Emit per-account folder trees:
    //    - In Unified mode: only non-common top-level custom folders not already nested under Unified.
    //    - In All Folders mode: all folders for each account.
    QMap<qint64, QVector<RawFolderEntry>> byAccount;
    for (const auto &e : allEntries) {
        if (unifiedMode && claimedInUnified.contains(e.id)) {
            continue;
        }
        byAccount[e.accountId].append(e);
    }

    for (auto it = byAccount.begin(); it != byAccount.end(); ++it) {
        std::sort(it.value().begin(), it.value().end(), [](const RawFolderEntry &a, const RawFolderEntry &b) {
            if (a.role == QStringLiteral("inbox") && b.role != QStringLiteral("inbox")) return true;
            if (b.role == QStringLiteral("inbox") && a.role != QStringLiteral("inbox")) return false;
            return a.effectivePath.compare(b.effectivePath, Qt::CaseInsensitive) < 0;
        });
        const QString accKey = QStringLiteral("acc:%1").arg(it.key());
        const bool accExpanded = isKeyExpanded(accKey);
        const QString headerTitle = accountEmails.value(it.key()).isEmpty()
            ? QStringLiteral("Account %1").arg(it.key())
            : accountEmails.value(it.key());
        m_items.append(FolderItem{
            0, it.key(), headerTitle, QString(), accKey, QString(), QString(), 0, 0, true, accExpanded, true, false
        });
        if (!accExpanded) {
            continue;
        }
        QVector<FolderItem> accItems;
        QVector<QString> accEffPaths;
        QVector<QString> accDelims;
        accItems.reserve(it.value().size());
        accEffPaths.reserve(it.value().size());
        accDelims.reserve(it.value().size());
        for (const auto &e : it.value()) {
            const int depth = qMax(0, static_cast<int>(e.effectivePath.split(e.delimiter, Qt::SkipEmptyParts).size()) - 1);
            accItems.append(FolderItem{
                e.id,
                e.accountId,
                e.name,
                e.fullPath,
                QStringLiteral("folder:%1:%2").arg(e.accountId).arg(e.fullPath),
                e.role,
                iconForRole(e.role),
                e.unreadCount,
                depth,
                false,
                true,
                false,
                false
            });
            accEffPaths.append(e.effectivePath);
            accDelims.append(e.delimiter);
        }
        appendTreeItems(accItems, accEffPaths, accDelims);
    }

    endResetModel();
}
