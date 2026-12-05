#pragma once

#include "core/AppState.h"

#include <base/dbus.h>

#include <string>

namespace pelliper::core {

class DbusNotifier
{
public:
    explicit DbusNotifier(cutefish::base::dbus::Connection* sessionBus);

    void notifyNewMessage(const MessageSummary& msg);
    void notify(const std::string& summary, const std::string& body);

private:
    cutefish::base::dbus::Proxy m_proxy;
};

} // namespace pelliper::core
