#include "core/DbusNotifier.h"

#include <cstdint>
#include <map>
#include <vector>

namespace pelliper::core {

DbusNotifier::DbusNotifier(cutefish::base::dbus::Connection* sessionBus)
    : m_proxy(sessionBus,
              "org.freedesktop.Notifications",
              "/org/freedesktop/Notifications",
              "org.freedesktop.Notifications")
{
}

void DbusNotifier::notifyNewMessage(const MessageSummary& msg)
{
    const std::string& sender = msg.fromName.empty() ? msg.fromAddr : msg.fromName;
    const std::string summary = sender.empty() ? msg.subject : (sender + " — " + msg.subject);
    notify(summary, msg.snippet);
}

void DbusNotifier::notify(const std::string& summary, const std::string& body)
{
    if (!m_proxy.isValid()) {
        return;
    }
    const std::vector<std::string> actions;
    const std::map<std::string, cutefish::base::dbus::Variant> hints;
    m_proxy.send("Notify",
                 std::string("Pelliper"),
                 uint32_t(0),
                 std::string("mail-unread"),
                 summary,
                 body,
                 actions,
                 hints,
                 int32_t(5000));
}

} // namespace pelliper::core
