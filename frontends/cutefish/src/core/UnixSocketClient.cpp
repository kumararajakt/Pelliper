#include "core/UnixSocketClient.h"

#include <base/paths.h>
#include <base/process.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>

namespace pelliper::core {

namespace {
constexpr auto kReconnectDelay = std::chrono::seconds(2);
}

UnixSocketClient::UnixSocketClient(cutefish::base::EventLoop* loop)
    : m_loop(loop ? *loop : *cutefish::base::EventLoop::current())
    , m_socket(&m_loop)
{
    m_socket.onReadyRead = [this]() { handleReadyRead(); };

    m_socket.onDisconnected = [this]() {
        m_pendingCallbacks.clear();
        if (m_connected) {
            m_connected = false;
            if (onConnectionChanged) {
                onConnectionChanged(false);
            }
        }
        setStatus("Disconnected");
        scheduleReconnect();
    };

    m_socket.onError = [this]() {
        m_pendingCallbacks.clear();
        if (m_connected) {
            m_connected = false;
            if (onConnectionChanged) {
                onConnectionChanged(false);
            }
        }
        setStatus("Daemon offline: " + m_socket.errorText());
        trySpawnDaemon();
        scheduleReconnect();
    };
}

UnixSocketClient::~UnixSocketClient()
{
    cancelReconnectTimer();
}

std::string UnixSocketClient::socketPath() const
{
    if (const char* xdgRuntime = std::getenv("XDG_RUNTIME_DIR"); xdgRuntime && *xdgRuntime) {
        return std::string(xdgRuntime) + "/pelliper/daemon.sock";
    }
    std::string runtimeDir = cutefish::base::paths::runtimeDirectory();
    if (runtimeDir.empty()) {
        runtimeDir = "/tmp";
    }
    return runtimeDir + "/pelliper/daemon.sock";
}

void UnixSocketClient::setStatus(std::string status)
{
    if (m_statusText == status) {
        return;
    }
    m_statusText = std::move(status);
    if (onStatusChanged) {
        onStatusChanged(m_statusText);
    }
}

void UnixSocketClient::scheduleReconnect()
{
    if (m_reconnectTimerId != 0) {
        return;
    }
    m_reconnectTimerId = m_loop.startTimer(kReconnectDelay, false, [this]() {
        m_reconnectTimerId = 0;
        connectToDaemon();
    });
}

void UnixSocketClient::cancelReconnectTimer()
{
    if (m_reconnectTimerId != 0) {
        m_loop.stopTimer(m_reconnectTimerId);
        m_reconnectTimerId = 0;
    }
}

void UnixSocketClient::connectToDaemon()
{
    if (m_socket.isConnected()) {
        return;
    }

    cancelReconnectTimer();
    setStatus("Connecting…");

    if (!m_socket.connectToPath(socketPath())) {
        setStatus("Daemon offline: " + m_socket.errorText());
        trySpawnDaemon();
        scheduleReconnect();
        return;
    }

    m_connected = true;
    m_spawnAttempted = false;
    setStatus("Connected");
    if (onConnectionChanged) {
        onConnectionChanged(true);
    }
}

void UnixSocketClient::trySpawnDaemon()
{
    if (m_spawnAttempted) {
        return;
    }
    m_spawnAttempted = true;

    namespace fs = std::filesystem;
    std::string daemonBin = cutefish::base::paths::findExecutable("pelliper-daemon");

    if (daemonBin.empty()) {
        std::error_code ec;
        const fs::path exePath = fs::read_symlink("/proc/self/exe", ec);
        if (!ec) {
            const std::vector<fs::path> candidates = {
                exePath.parent_path() / "pelliper-daemon",
                exePath.parent_path() / "../daemon/target/debug/pelliper-daemon",
                exePath.parent_path() / "../daemon/target/release/pelliper-daemon",
                exePath.parent_path() / "../../daemon/target/debug/pelliper-daemon",
                exePath.parent_path() / "../../daemon/target/release/pelliper-daemon",
            };
            for (const auto& candidate : candidates) {
                if (fs::exists(candidate, ec)) {
                    daemonBin = fs::weakly_canonical(candidate, ec).string();
                    break;
                }
            }
        }
    }

    if (!daemonBin.empty()) {
        cutefish::base::Process::startDetached(daemonBin);
    }
}

int UnixSocketClient::sendRequest(std::string_view method,
                                  JsonValue params,
                                  ResponseCallback callback)
{
    if (!m_connected) {
        return -1;
    }

    const int id = m_nextId++;
    JsonValue req = JsonValue::object({
        {"jsonrpc", JsonValue("2.0")},
        {"id", JsonValue(id)},
        {"method", JsonValue(method)},
        {"params", params.isNull() ? JsonValue::object() : std::move(params)},
    });

    if (callback) {
        m_pendingCallbacks.emplace(id, std::move(callback));
    }

    std::string line = req.serialize(true);
    line.push_back('\n');
    if (!m_socket.write(line)) {
        m_pendingCallbacks.erase(id);
        return -1;
    }
    return id;
}

void UnixSocketClient::handleReadyRead()
{
    m_readBuffer.append(m_socket.readAll());

    size_t pos = 0;
    while (true) {
        const size_t nl = m_readBuffer.find('\n', pos);
        if (nl == std::string::npos) {
            break;
        }
        std::string_view line(m_readBuffer.data() + pos, nl - pos);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        if (!line.empty()) {
            handleLine(line);
        }
        pos = nl + 1;
    }

    if (pos > 0) {
        m_readBuffer.erase(0, pos);
    }
}

void UnixSocketClient::handleLine(std::string_view line)
{
    auto parsed = JsonValue::parse(line);
    if (!parsed || !parsed->isObject()) {
        std::cerr << "[UnixSocketClient] JSON parse failed: " << line << '\n';
        return;
    }

    const JsonValue& obj = *parsed;
    if (obj.contains("id") && !obj["id"].isNull()) {
        const int id = static_cast<int>(obj["id"].toInt(-1));
        auto it = m_pendingCallbacks.find(id);
        if (it != m_pendingCallbacks.end()) {
            auto cb = std::move(it->second);
            m_pendingCallbacks.erase(it);
            cb(obj["result"], obj["error"]);
        }
        return;
    }

    if (obj.contains("method")) {
        const std::string method = obj["method"].toString();
        std::cerr << "[UnixSocketClient] notification: " << method << '\n';
        if (onNotification) {
            onNotification(method, obj["params"]);
        }
    }
}

} // namespace pelliper::core
