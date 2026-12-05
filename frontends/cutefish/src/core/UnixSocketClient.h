#pragma once

#include <base/event_loop.h>
#include <base/json.h>
#include <base/local_socket.h>

#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace pelliper::core {

class UnixSocketClient
{
public:
    using JsonValue = cutefish::base::json::Value;
    using ResponseCallback = std::function<void(const JsonValue& result, const JsonValue& error)>;
    using NotificationCallback = std::function<void(std::string_view method, const JsonValue& params)>;

    explicit UnixSocketClient(cutefish::base::EventLoop* loop = nullptr);
    ~UnixSocketClient();

    UnixSocketClient(const UnixSocketClient&) = delete;
    UnixSocketClient& operator=(const UnixSocketClient&) = delete;

    void connectToDaemon();
    bool isConnected() const { return m_connected; }
    const std::string& statusText() const { return m_statusText; }

    int sendRequest(std::string_view method,
                    JsonValue params = JsonValue::object(),
                    ResponseCallback callback = {});

    std::function<void(bool connected)> onConnectionChanged;
    std::function<void(const std::string& status)> onStatusChanged;
    NotificationCallback onNotification;

private:
    std::string socketPath() const;
    void trySpawnDaemon();
    void scheduleReconnect();
    void cancelReconnectTimer();
    void setStatus(std::string status);
    void handleReadyRead();
    void handleLine(std::string_view line);

    cutefish::base::EventLoop& m_loop;
    cutefish::base::LocalSocket m_socket;
    std::string m_readBuffer;
    bool m_connected = false;
    bool m_spawnAttempted = false;
    int m_nextId = 1;
    int m_reconnectTimerId = 0;
    std::string m_statusText = "Connecting…";
    std::unordered_map<int, ResponseCallback> m_pendingCallbacks;
};

} // namespace pelliper::core
