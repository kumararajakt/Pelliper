#include "DaemonClient.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>

DaemonClient::DaemonClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QLocalSocket(this))
    , m_pingTimer(new QTimer(this))
    , m_pongTimeoutTimer(new QTimer(this))
{
    connect(m_socket, &QLocalSocket::connected, this, &DaemonClient::onConnected);
    connect(m_socket, &QLocalSocket::disconnected, this, &DaemonClient::onDisconnected);
    connect(m_socket, &QLocalSocket::readyRead, this, &DaemonClient::onReadyRead);
    connect(m_socket, &QLocalSocket::errorOccurred, this, &DaemonClient::onErrorOccurred);

    m_pingTimer->setInterval(30000);
    connect(m_pingTimer, &QTimer::timeout, this, &DaemonClient::sendHeartbeatPing);

    m_pongTimeoutTimer->setSingleShot(true);
    m_pongTimeoutTimer->setInterval(5000);
    connect(m_pongTimeoutTimer, &QTimer::timeout, this, &DaemonClient::onPongTimeout);
}

bool DaemonClient::isConnected() const
{
    return m_connected;
}

QString DaemonClient::statusText() const
{
    return m_statusText;
}

QString DaemonClient::socketPath() const
{
    const QString runtimeDir = qEnvironmentVariable("XDG_RUNTIME_DIR", QDir::tempPath());
    return runtimeDir + QStringLiteral("/pelliper/daemon.sock");
}

QString DaemonClient::resolveDaemonBinary() const
{
    const QString envBin = qEnvironmentVariable("PELLIPER_DAEMON_BIN");
    if (!envBin.isEmpty() && QFileInfo(envBin).isExecutable()) {
        return envBin;
    }

    const QString siblingBin = QCoreApplication::applicationDirPath() + QStringLiteral("/pelliper-daemon");
    if (QFileInfo(siblingBin).isExecutable()) {
        return siblingBin;
    }

    return QStandardPaths::findExecutable(QStringLiteral("pelliper-daemon"));
}

void DaemonClient::connectToDaemon()
{
    if (m_socket->state() == QLocalSocket::ConnectedState
        || m_socket->state() == QLocalSocket::ConnectingState) {
        return;
    }

    m_statusText = QStringLiteral("Connecting…");
    Q_EMIT statusTextChanged();
    m_socket->connectToServer(socketPath());
}

int DaemonClient::sendRequest(const QString &method, const QJsonObject &params)
{
    if (!m_connected) {
        return -1;
    }

    const int id = m_nextId++;
    QJsonObject req;
    req.insert(QStringLiteral("jsonrpc"), QStringLiteral("2.0"));
    req.insert(QStringLiteral("id"), id);
    req.insert(QStringLiteral("method"), method);
    req.insert(QStringLiteral("params"), params);

    QByteArray line = QJsonDocument(req).toJson(QJsonDocument::Compact);
    line.append('\n');
    m_socket->write(line);
    return id;
}

void DaemonClient::shutdownDaemon()
{
    if (!m_connected) {
        return;
    }
    sendRequest(QStringLiteral("daemon.shutdown"));
    m_socket->flush();
    m_socket->waitForBytesWritten(300);
}

void DaemonClient::onConnected()
{
    m_connected = true;
    m_spawnAttempted = false;
    m_restartingForUpdate = false;
    m_statusText = QStringLiteral("Connected");
    Q_EMIT connectedChanged();
    Q_EMIT statusTextChanged();

    m_statusReqId = sendRequest(QStringLiteral("daemon.status"));
    m_pingTimer->start();
}

void DaemonClient::onDisconnected()
{
    m_pingTimer->stop();
    m_pongTimeoutTimer->stop();
    m_pingReqId = -1;
    m_statusReqId = -1;

    if (m_connected) {
        m_connected = false;
        Q_EMIT connectedChanged();
    }
    m_statusText = m_restartingForUpdate
        ? QStringLiteral("Restarting updated daemon…")
        : QStringLiteral("Disconnected");
    Q_EMIT statusTextChanged();

    QTimer::singleShot(m_restartingForUpdate ? 300 : 2000, this, &DaemonClient::connectToDaemon);
}

void DaemonClient::onErrorOccurred(QLocalSocket::LocalSocketError)
{
    m_pingTimer->stop();
    m_pongTimeoutTimer->stop();
    m_pingReqId = -1;

    if (!m_spawnAttempted) {
        m_spawnAttempted = true;
        trySpawnDaemon();
    }
    m_statusText = QStringLiteral("Daemon offline");
    Q_EMIT statusTextChanged();
    QTimer::singleShot(1500, this, &DaemonClient::connectToDaemon);
}

void DaemonClient::sendHeartbeatPing()
{
    if (!m_connected || m_pingReqId != -1) {
        return;
    }
    m_pingReqId = sendRequest(QStringLiteral("daemon.ping"));
    if (m_pingReqId != -1) {
        m_pongTimeoutTimer->start();
    }
}

void DaemonClient::onPongTimeout()
{
    if (m_connected && m_pingReqId != -1) {
        m_pingReqId = -1;
        m_socket->abort();
    }
}

void DaemonClient::trySpawnDaemon()
{
    const QString bin = resolveDaemonBinary();
    if (!bin.isEmpty()) {
        QProcess::startDetached(bin, {});
    }
}

void DaemonClient::onReadyRead()
{
    m_readBuffer.append(m_socket->readAll());
    while (true) {
        const int idx = m_readBuffer.indexOf('\n');
        if (idx < 0) {
            break;
        }
        const QByteArray line = m_readBuffer.left(idx).trimmed();
        m_readBuffer.remove(0, idx + 1);
        if (line.isEmpty()) {
            continue;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(line);
        if (!doc.isObject()) {
            continue;
        }
        const QJsonObject obj = doc.object();
        if (obj.contains(QStringLiteral("id"))) {
            const int respId = obj.value(QStringLiteral("id")).toInt();
            const QJsonObject result = obj.value(QStringLiteral("result")).toObject();
            const QJsonObject error = obj.value(QStringLiteral("error")).toObject();

            if (respId == m_pingReqId) {
                m_pingReqId = -1;
                m_pongTimeoutTimer->stop();
                continue;
            }

            if (respId == m_statusReqId) {
                m_statusReqId = -1;
                const qint64 runningMtime = result.value(QStringLiteral("exe_mtime_secs")).toInteger(0);
                const QString bin = resolveDaemonBinary();
                if (runningMtime > 0 && !bin.isEmpty()) {
                    const qint64 diskMtime = QFileInfo(bin).lastModified().toSecsSinceEpoch();
                    if (diskMtime > runningMtime && !m_restartingForUpdate) {
                        m_restartingForUpdate = true;
                        sendRequest(QStringLiteral("daemon.shutdown"));
                    }
                }
            }

            Q_EMIT responseReceived(respId, result, error);
        } else if (obj.contains(QStringLiteral("method"))) {
            Q_EMIT notificationReceived(
                obj.value(QStringLiteral("method")).toString(),
                obj.value(QStringLiteral("params")).toObject());
        }
    }
}
