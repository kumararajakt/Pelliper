#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "app/AppSettings.h"
#include "app/AvatarImageProvider.h"
#include "app/CalendarController.h"
#include "app/ContactsController.h"
#include "app/MessageController.h"
#include "ipc/DaemonClient.h"
#include "models/FolderModel.h"
#include "models/ThreadListModel.h"

#ifdef HAVE_WEBENGINE
#include "web/CidSchemeHandler.h"
#endif

namespace {

class MockDaemon
{
public:
    MockDaemon()
    {
        const bool tmpValid = m_tmpDir.isValid();
        Q_ASSERT(tmpValid);
        Q_UNUSED(tmpValid);
        qputenv("XDG_RUNTIME_DIR", m_tmpDir.path().toUtf8());
        QDir(m_tmpDir.path()).mkpath(QStringLiteral("pelliper"));
        const QString sockPath = m_tmpDir.path() + QStringLiteral("/pelliper/daemon.sock");
        const bool listening = m_server.listen(sockPath);
        Q_ASSERT(listening);
        Q_UNUSED(listening);

        QObject::connect(&m_server, &QLocalServer::newConnection, &m_server, [this]() {
            auto *conn = m_server.nextPendingConnection();
            m_conns.append(conn);
            QObject::connect(conn, &QLocalSocket::readyRead, conn, [this, conn]() {
                while (conn->canReadLine()) {
                    const QByteArray line = conn->readLine().trimmed();
                    const QJsonObject req = QJsonDocument::fromJson(line).object();
                    m_requests.append(req);
                    if (m_handler) {
                        m_handler(conn, req);
                    }
                }
            });
        });
    }

    void setHandler(std::function<void(QLocalSocket *, const QJsonObject &)> fn)
    {
        m_handler = std::move(fn);
    }

    void sendResponse(QLocalSocket *conn, int id, const QJsonObject &result, const QJsonObject &error = {})
    {
        QJsonObject resp;
        resp.insert(QStringLiteral("jsonrpc"), QStringLiteral("2.0"));
        resp.insert(QStringLiteral("id"), id);
        if (!error.isEmpty()) {
            resp.insert(QStringLiteral("error"), error);
        } else {
            resp.insert(QStringLiteral("result"), result);
        }
        conn->write(QJsonDocument(resp).toJson(QJsonDocument::Compact) + "\n");
        conn->flush();
    }

    void sendNotification(const QString &method, const QJsonObject &params)
    {
        QJsonObject notif;
        notif.insert(QStringLiteral("jsonrpc"), QStringLiteral("2.0"));
        notif.insert(QStringLiteral("method"), method);
        notif.insert(QStringLiteral("params"), params);
        const QByteArray payload = QJsonDocument(notif).toJson(QJsonDocument::Compact) + "\n";
        for (QLocalSocket *conn : std::as_const(m_conns)) {
            conn->write(payload);
            conn->flush();
        }
    }

    bool connectClient(DaemonClient &client)
    {
        client.connectToDaemon();
        return QTest::qWaitFor([&client]() { return client.isConnected(); }, 2000);
    }

    QList<QJsonObject> requests() const { return m_requests; }
    QLocalSocket *firstConnection() const { return m_conns.isEmpty() ? nullptr : m_conns.first(); }

private:
    QTemporaryDir m_tmpDir;
    QLocalServer m_server;
    QList<QLocalSocket *> m_conns;
    QList<QJsonObject> m_requests;
    std::function<void(QLocalSocket *, const QJsonObject &)> m_handler;
};

} // namespace

class PelliperTests : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName(QStringLiteral("PelliperUnitTests"));
        QCoreApplication::setApplicationName(QStringLiteral("PelliperUnitTests"));
    }

    void testSanitizeAttachmentFilename()
    {
        QCOMPARE(MessageController::sanitizeAttachmentFilename(QStringLiteral("../../.bashrc")),
                 QStringLiteral("bashrc"));
        QCOMPARE(MessageController::sanitizeAttachmentFilename(QStringLiteral("/etc/passwd")),
                 QStringLiteral("passwd"));
        QCOMPARE(MessageController::sanitizeAttachmentFilename(QStringLiteral("..\\..\\evil\\cmd.exe")),
                 QStringLiteral("cmd.exe"));
        QCOMPARE(MessageController::sanitizeAttachmentFilename(QStringLiteral(".")),
                 QStringLiteral("attachment"));
        QCOMPARE(MessageController::sanitizeAttachmentFilename(QStringLiteral("..")),
                 QStringLiteral("attachment"));
        QCOMPARE(MessageController::sanitizeAttachmentFilename(QStringLiteral("...")),
                 QStringLiteral("attachment"));
        QCOMPARE(MessageController::sanitizeAttachmentFilename(QString()),
                 QStringLiteral("attachment"));
        QCOMPARE(MessageController::sanitizeAttachmentFilename(QStringLiteral("   ")),
                 QStringLiteral("attachment"));
        QCOMPARE(MessageController::sanitizeAttachmentFilename(QStringLiteral("invoice\n2026.pdf")),
                 QStringLiteral("invoice2026.pdf"));
        QCOMPARE(MessageController::sanitizeAttachmentFilename(QStringLiteral("normal report.pdf")),
                 QStringLiteral("normal report.pdf"));
    }

    void testSaveAllAttachmentsStaysInsideDirAndDeduplicates()
    {
        MockDaemon daemon;
        QTemporaryDir srcDir;
        QTemporaryDir destDir;
        QVERIFY(srcDir.isValid() && destDir.isValid());

        const QString srcFile1 = srcDir.filePath(QStringLiteral("src1.bin"));
        const QString srcFile2 = srcDir.filePath(QStringLiteral("src2.bin"));
        {
            QFile f1(srcFile1);
            QVERIFY(f1.open(QIODevice::WriteOnly));
            f1.write("ONE");
            QFile f2(srcFile2);
            QVERIFY(f2.open(QIODevice::WriteOnly));
            f2.write("TWO");
        }

        daemon.setHandler([&](QLocalSocket *conn, const QJsonObject &req) {
            const int id = req.value(QStringLiteral("id")).toInt();
            const QString method = req.value(QStringLiteral("method")).toString();
            if (method == QStringLiteral("message.get")) {
                QJsonArray atts;
                atts.append(QJsonObject{
                    {QStringLiteral("id"), 101},
                    {QStringLiteral("filename"), QStringLiteral("../../.evil.txt")},
                    {QStringLiteral("is_inline"), false}
                });
                atts.append(QJsonObject{
                    {QStringLiteral("id"), 102},
                    {QStringLiteral("filename"), QStringLiteral("evil.txt")},
                    {QStringLiteral("is_inline"), false}
                });
                QJsonObject msg{
                    {QStringLiteral("id"), 42},
                    {QStringLiteral("account_id"), 1},
                    {QStringLiteral("subject"), QStringLiteral("Test")},
                    {QStringLiteral("attachments"), atts}
                };
                daemon.sendResponse(conn, id, QJsonObject{{QStringLiteral("message"), msg}});
            } else if (method == QStringLiteral("attachment.get")) {
                const qint64 attId = req.value(QStringLiteral("params")).toObject().value(QStringLiteral("attachment_id")).toInteger();
                daemon.sendResponse(conn, id, QJsonObject{
                    {QStringLiteral("local_path"), attId == 101 ? srcFile1 : srcFile2}
                });
            }
        });

        DaemonClient client;
        QVERIFY(daemon.connectClient(client));
        MessageController msgCtrl(&client);

        QSignalSpy msgSpy(&msgCtrl, &MessageController::messageChanged);
        msgCtrl.openMessage(1, 42);
        QVERIFY(QTest::qWaitFor([&]() { return msgCtrl.attachments().size() == 2; }, 2000));

        QSignalSpy savedSpy(&msgCtrl, &MessageController::attachmentSaved);
        msgCtrl.saveAllAttachments(QUrl::fromLocalFile(destDir.path()));
        QVERIFY(QTest::qWaitFor([&]() { return savedSpy.count() == 2; }, 2000));

        QVERIFY(QFile::exists(destDir.filePath(QStringLiteral("evil.txt"))));
        QVERIFY(QFile::exists(destDir.filePath(QStringLiteral("evil (1).txt"))));
        QVERIFY(!QFile::exists(QDir(destDir.path()).filePath(QStringLiteral("../../.evil.txt"))));
    }

#ifdef HAVE_WEBENGINE
    void testCidSchemeHandlerTokenRegistry()
    {
        CidSchemeHandler::clearRegisteredFiles();
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString imgPath = tmp.filePath(QStringLiteral("inline.png"));
        {
            QFile f(imgPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("PNG");
        }

        // Unregistered and traversal paths must never resolve
        QVERIFY(CidSchemeHandler::resolveToken(QStringLiteral("/etc/passwd")).isEmpty());
        QVERIFY(CidSchemeHandler::resolveToken(QStringLiteral("../../etc/passwd")).isEmpty());
        QVERIFY(CidSchemeHandler::resolveToken(imgPath).isEmpty());
        QVERIFY(CidSchemeHandler::registerFile(tmp.filePath(QStringLiteral("missing.png"))).isEmpty());

        const QString token = CidSchemeHandler::registerFile(imgPath);
        QCOMPARE(token.size(), 32);
        QCOMPARE(CidSchemeHandler::registerFile(imgPath), token);
        QCOMPARE(CidSchemeHandler::resolveToken(token), QFileInfo(imgPath).canonicalFilePath());

        CidSchemeHandler::clearRegisteredFiles();
        QVERIFY(CidSchemeHandler::resolveToken(token).isEmpty());
    }
#endif

    void testDecodeImapUtf7()
    {
        QCOMPARE(FolderModel::decodeImapUtf7(QStringLiteral("Cloud &- Infrastructure")),
                 QStringLiteral("Cloud & Infrastructure"));
        QCOMPARE(FolderModel::decodeImapUtf7(QStringLiteral("Caf&AOk-")),
                 QString::fromUtf8("Caf\xC3\xA9"));
        QCOMPARE(FolderModel::decodeImapUtf7(QStringLiteral("&ZeVnLIqe-")),
                 QString::fromUtf8("\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E"));
        QCOMPARE(FolderModel::decodeImapUtf7(QStringLiteral("R&D")),
                 QStringLiteral("R&D"));
        QCOMPARE(FolderModel::decodeImapUtf7(QStringLiteral("Q&A - 2026")),
                 QStringLiteral("Q&A - 2026"));
        QCOMPARE(FolderModel::decodeImapUtf7(QStringLiteral("A&B-C")),
                 QStringLiteral("A&B-C"));
        QCOMPARE(FolderModel::decodeImapUtf7(QStringLiteral("Plain Folder")),
                 QStringLiteral("Plain Folder"));
    }

    void testFolderModelUnifiedAndHierarchical()
    {
        MockDaemon daemon;
        daemon.setHandler([&](QLocalSocket *conn, const QJsonObject &req) {
            const int id = req.value(QStringLiteral("id")).toInt();
            if (req.value(QStringLiteral("method")).toString() == QStringLiteral("folder.list")) {
                QJsonArray folders;
                folders.append(QJsonObject{
                    {QStringLiteral("id"), 1}, {QStringLiteral("account_id"), 10},
                    {QStringLiteral("account_email"), QStringLiteral("a@example.com")},
                    {QStringLiteral("name"), QStringLiteral("INBOX")},
                    {QStringLiteral("full_path"), QStringLiteral("INBOX")},
                    {QStringLiteral("role"), QStringLiteral("inbox")},
                    {QStringLiteral("unread_count"), 3}, {QStringLiteral("total_count"), 10}
                });
                folders.append(QJsonObject{
                    {QStringLiteral("id"), 2}, {QStringLiteral("account_id"), 20},
                    {QStringLiteral("account_email"), QStringLiteral("b@example.com")},
                    {QStringLiteral("name"), QStringLiteral("INBOX")},
                    {QStringLiteral("full_path"), QStringLiteral("INBOX")},
                    {QStringLiteral("role"), QStringLiteral("inbox")},
                    {QStringLiteral("unread_count"), 5}, {QStringLiteral("total_count"), 20}
                });
                folders.append(QJsonObject{
                    {QStringLiteral("id"), 3}, {QStringLiteral("account_id"), 10},
                    {QStringLiteral("account_email"), QStringLiteral("a@example.com")},
                    {QStringLiteral("name"), QStringLiteral("Work")},
                    {QStringLiteral("full_path"), QStringLiteral("Work")},
                    {QStringLiteral("role"), QStringLiteral("custom")},
                    {QStringLiteral("unread_count"), 2}, {QStringLiteral("total_count"), 7}
                });
                folders.append(QJsonObject{
                    {QStringLiteral("id"), 4}, {QStringLiteral("account_id"), 10},
                    {QStringLiteral("account_email"), QStringLiteral("a@example.com")},
                    {QStringLiteral("name"), QStringLiteral("Trash")},
                    {QStringLiteral("full_path"), QStringLiteral("[Gmail]/Trash")},
                    {QStringLiteral("role"), QStringLiteral("trash")},
                    {QStringLiteral("unread_count"), 0}, {QStringLiteral("total_count"), 3}
                });
                folders.append(QJsonObject{
                    {QStringLiteral("id"), 5}, {QStringLiteral("account_id"), 10},
                    {QStringLiteral("account_email"), QStringLiteral("a@example.com")},
                    {QStringLiteral("name"), QStringLiteral("Indeed")},
                    {QStringLiteral("full_path"), QStringLiteral("[Gmail]/Trash/Indeed")},
                    {QStringLiteral("role"), QStringLiteral("custom")},
                    {QStringLiteral("unread_count"), 0}, {QStringLiteral("total_count"), 1}
                });
                folders.append(QJsonObject{
                    {QStringLiteral("id"), 6}, {QStringLiteral("account_id"), 10},
                    {QStringLiteral("account_email"), QStringLiteral("a@example.com")},
                    {QStringLiteral("name"), QStringLiteral("Naukri")},
                    {QStringLiteral("full_path"), QStringLiteral("Trash/Naukri")},
                    {QStringLiteral("role"), QStringLiteral("custom")},
                    {QStringLiteral("unread_count"), 0}, {QStringLiteral("total_count"), 1}
                });
                daemon.sendResponse(conn, id, QJsonObject{{QStringLiteral("folders"), folders}});
            }
        });

        DaemonClient client;
        FolderModel model(&client);
        QVERIFY(daemon.connectClient(client));
        QVERIFY(QTest::qWaitFor([&]() { return model.rowCount() > 0; }, 2000));

        // Thunderbird-style Unified mode:
        // 0: Unified header
        // 1: Inbox (2 accounts -> hasChildren=true, collapsed by default)
        // 2..6: Starred, Drafts, Sent, Archive, Spam
        // 7: Trash (1 account with 2 subfolders -> expanded by default!)
        // 8: Indeed (depth=1 under Trash)
        // 9: Naukri (depth=1 under Trash)
        // 10: a@example.com header (only non-common top-level custom folders)
        // 11: Work (depth=0) — Indeed & Naukri are NOT orphaned here!
        QCOMPARE(model.rowCount(), 12);
        QCOMPARE(model.data(model.index(0), FolderModel::NameRole).toString(), QStringLiteral("Unified"));
        QCOMPARE(model.data(model.index(1), FolderModel::RoleTypeRole).toString(), QStringLiteral("inbox"));
        QCOMPARE(model.data(model.index(1), FolderModel::UnreadCountRole).toInt(), 8);
        QCOMPARE(model.data(model.index(1), FolderModel::HasChildrenRole).toBool(), true);
        QCOMPARE(model.data(model.index(1), FolderModel::ExpandedRole).toBool(), false);
        QCOMPARE(model.totalCountFor(0, QStringLiteral("inbox")), 30);

        QCOMPARE(model.data(model.index(7), FolderModel::RoleTypeRole).toString(), QStringLiteral("trash"));
        QCOMPARE(model.data(model.index(7), FolderModel::HasChildrenRole).toBool(), true);
        QCOMPARE(model.data(model.index(7), FolderModel::ExpandedRole).toBool(), true);
        QCOMPARE(model.data(model.index(8), FolderModel::NameRole).toString(), QStringLiteral("Indeed"));
        QCOMPARE(model.data(model.index(8), FolderModel::DepthRole).toInt(), 1);
        QCOMPARE(model.data(model.index(9), FolderModel::NameRole).toString(), QStringLiteral("Naukri"));
        QCOMPARE(model.data(model.index(9), FolderModel::DepthRole).toInt(), 1);

        QCOMPARE(model.data(model.index(10), FolderModel::NameRole).toString(), QStringLiteral("a@example.com"));
        QCOMPARE(model.data(model.index(11), FolderModel::NameRole).toString(), QStringLiteral("Work"));
        QCOMPARE(model.data(model.index(11), FolderModel::DepthRole).toInt(), 0);

        // Expanding multi-account Inbox shows a@example.com and b@example.com Inboxes underneath
        const QString inboxKey = model.data(model.index(1), FolderModel::CollapseKeyRole).toString();
        model.toggleCollapsed(inboxKey);
        QCOMPARE(model.rowCount(), 14);
        QCOMPARE(model.data(model.index(2), FolderModel::NameRole).toString(), QStringLiteral("a@example.com"));
        QCOMPARE(model.data(model.index(2), FolderModel::IdRole).toLongLong(), 1LL);
        QCOMPARE(model.data(model.index(3), FolderModel::NameRole).toString(), QStringLiteral("b@example.com"));
        QCOMPARE(model.data(model.index(3), FolderModel::IdRole).toLongLong(), 2LL);
        // Collapse it back
        model.toggleCollapsed(inboxKey);
        QCOMPARE(model.rowCount(), 12);

        // Incremental folder.updated updates unified sum
        daemon.sendNotification(QStringLiteral("folder.updated"), QJsonObject{
            {QStringLiteral("folder_id"), 1},
            {QStringLiteral("unread_count"), 1},
            {QStringLiteral("total_count"), 10}
        });
        QVERIFY(QTest::qWaitFor([&]() {
            return model.data(model.index(1), FolderModel::UnreadCountRole).toInt() == 6;
        }, 2000));

        // Switch to per-account mode ("all") -> shows all folders (common + custom) per account
        model.setFolderMode(QStringLiteral("all"));
        QCOMPARE(model.rowCount(), 8); // 2 account headers + 6 folders total
    }

    void testThreadListModelSortAndClockFormat()
    {
        MockDaemon daemon;
        const qint64 todayAfternoon = QDateTime(QDate::currentDate(), QTime(15, 5)).toSecsSinceEpoch();
        const qint64 todayMorning = QDateTime(QDate::currentDate(), QTime(9, 15)).toSecsSinceEpoch();

        daemon.setHandler([&](QLocalSocket *conn, const QJsonObject &req) {
            const int id = req.value(QStringLiteral("id")).toInt();
            if (req.value(QStringLiteral("method")).toString() == QStringLiteral("message.search")) {
                QJsonArray msgs;
                msgs.append(QJsonObject{
                    {QStringLiteral("id"), 1}, {QStringLiteral("account_id"), 1}, {QStringLiteral("folder_id"), 1},
                    {QStringLiteral("from_json"), QStringLiteral("[{\"name\":\"Alice\",\"address\":\"alice@example.com\"}]")},
                    {QStringLiteral("subject"), QStringLiteral("Afternoon")},
                    {QStringLiteral("date_ts"), todayAfternoon},
                    {QStringLiteral("size_bytes"), 100},
                    {QStringLiteral("flags_bitmask"), 0}
                });
                msgs.append(QJsonObject{
                    {QStringLiteral("id"), 2}, {QStringLiteral("account_id"), 1}, {QStringLiteral("folder_id"), 1},
                    {QStringLiteral("from_json"), QStringLiteral("[{\"name\":\"Bob\",\"address\":\"bob@example.com\"}]")},
                    {QStringLiteral("subject"), QStringLiteral("Morning")},
                    {QStringLiteral("date_ts"), todayMorning},
                    {QStringLiteral("size_bytes"), 5000},
                    {QStringLiteral("flags_bitmask"), 1}
                });
                daemon.sendResponse(conn, id, QJsonObject{{QStringLiteral("messages"), msgs}});
            }
        });

        DaemonClient client;
        QVERIFY(daemon.connectClient(client));
        ThreadListModel model(&client);
        model.setClockFormat(QStringLiteral("24h"));
        model.search(QString(), 1, false, QStringLiteral("inbox"));
        QVERIFY(QTest::qWaitFor([&]() { return model.rowCount() == 2; }, 2000));

        QCOMPARE(model.data(model.index(0), ThreadListModel::TimestampTextRole).toString(), QStringLiteral("15:05"));

        // Switch to 12h clock format live
        model.setClockFormat(QStringLiteral("12h"));
        QVERIFY(model.data(model.index(0), ThreadListModel::TimestampTextRole).toString().contains(QStringLiteral("3:05")));

        // Sort by largest
        model.setSortOrder(QStringLiteral("largest"));
        QCOMPARE(model.data(model.index(0), ThreadListModel::MessageIdRole).toLongLong(), 2LL);

        // Optimistic flag update and removal
        model.updateFlagsOptimistic(2, true, true);
        QCOMPARE(model.data(model.index(0), ThreadListModel::UnreadRole).toBool(), true);
        QCOMPARE(model.data(model.index(0), ThreadListModel::StarredRole).toBool(), true);
        model.removeMessageOptimistic(2);
        QCOMPARE(model.rowCount(), 1);
    }

    void testCalendarAndContactsMultiSync()
    {
        MockDaemon daemon;
        QList<int> calSyncIds;
        QList<int> bookSyncIds;

        daemon.setHandler([&](QLocalSocket *, const QJsonObject &req) {
            const QString method = req.value(QStringLiteral("method")).toString();
            const int id = req.value(QStringLiteral("id")).toInt();
            if (method == QStringLiteral("calendar.sync")) {
                calSyncIds.append(id);
            } else if (method == QStringLiteral("contacts.sync_book")) {
                bookSyncIds.append(id);
            }
        });

        DaemonClient client;
        QVERIFY(daemon.connectClient(client));

        CalendarController cal(&client);
        QSignalSpy calErrSpy(&cal, &CalendarController::calendarError);
        cal.syncCalendar(10);
        cal.syncCalendar(20);
        QVERIFY(cal.syncing());
        QVERIFY(QTest::qWaitFor([&]() { return calSyncIds.size() == 2; }, 2000));

        daemon.sendResponse(daemon.firstConnection(), calSyncIds[0], {}, QJsonObject{{QStringLiteral("message"), QStringLiteral("Cal 10 failed")}});
        QVERIFY(QTest::qWaitFor([&]() { return calErrSpy.count() == 1; }, 2000));
        QVERIFY(cal.syncing());

        daemon.sendResponse(daemon.firstConnection(), calSyncIds[1], QJsonObject{});
        QVERIFY(QTest::qWaitFor([&]() { return !cal.syncing(); }, 2000));

        ContactsController contacts(&client);
        QSignalSpy contactErrSpy(&contacts, &ContactsController::contactsError);
        contacts.syncBook(1);
        contacts.syncBook(2);
        QVERIFY(contacts.syncing());
        QVERIFY(QTest::qWaitFor([&]() { return bookSyncIds.size() == 2; }, 2000));

        daemon.sendResponse(daemon.firstConnection(), bookSyncIds[0], {}, QJsonObject{{QStringLiteral("message"), QStringLiteral("Book 1 failed")}});
        QVERIFY(QTest::qWaitFor([&]() { return contactErrSpy.count() == 1; }, 2000));
        QVERIFY(contacts.syncing());

        daemon.sendResponse(daemon.firstConnection(), bookSyncIds[1], QJsonObject{});
        QVERIFY(QTest::qWaitFor([&]() { return !contacts.syncing(); }, 2000));
    }

    void testAvatarPrivacyGate()
    {
        AppSettings settings;
        settings.setBlockRemoteImages(true);
        settings.untrustSenderForImages(QStringLiteral("alice@example.com"));

        AvatarImageProvider provider(&settings);
        QQuickImageResponse *resp = provider.requestImageResponse(QStringLiteral("alice@example.com"), QSize(48, 48));
        QSignalSpy spy(resp, &QQuickImageResponse::finished);
        QVERIFY(spy.wait(2000));
        QCOMPARE(resp->errorString(), QStringLiteral("No avatar"));
        QCOMPARE(resp->textureFactory(), nullptr);
        delete resp;
    }
};

QTEST_MAIN(PelliperTests)
#include "test_pelliper.moc"
