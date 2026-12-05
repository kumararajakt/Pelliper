#include "core/SettingsStore.h"

#include <base/json.h>
#include <base/paths.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace pelliper::core {

SettingsStore::SettingsStore()
{
    std::string configHome;
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg) {
        configHome = xdg;
    } else {
        configHome = cutefish::base::paths::configHome();
    }
    m_configPath = configHome + "/pelliper/cutefish.json";
    load();
}

void SettingsStore::load()
{
    std::ifstream in(m_configPath);
    if (!in.is_open()) {
        return;
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();
    auto parsed = cutefish::base::json::Value::parse(buffer.str());
    if (!parsed || !parsed->isObject()) {
        return;
    }

    const auto& obj = *parsed;
    m_settings.windowWidth = static_cast<int>(obj["windowWidth"].toInt(m_settings.windowWidth));
    m_settings.windowHeight = static_cast<int>(obj["windowHeight"].toInt(m_settings.windowHeight));
    m_settings.folderSidebarWidth = static_cast<int>(obj["folderSidebarWidth"].toInt(m_settings.folderSidebarWidth));
    m_settings.messageListWidth = static_cast<int>(obj["messageListWidth"].toInt(m_settings.messageListWidth));
    m_settings.showBodyPreview = obj["showBodyPreview"].toBool(m_settings.showBodyPreview);
    m_settings.folderMode = obj["folderMode"].toString(m_settings.folderMode);
    m_settings.undoSendDelaySeconds = static_cast<int>(obj["undoSendDelaySeconds"].toInt(m_settings.undoSendDelaySeconds));
    m_settings.blockRemoteImages = obj["blockRemoteImages"].toBool(m_settings.blockRemoteImages);
}

bool SettingsStore::save() const
{
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::create_directories(fs::path(m_configPath).parent_path(), ec);
    if (ec) {
        return false;
    }

    using JsonValue = cutefish::base::json::Value;
    JsonValue obj = JsonValue::object({
        {"windowWidth", JsonValue(m_settings.windowWidth)},
        {"windowHeight", JsonValue(m_settings.windowHeight)},
        {"folderSidebarWidth", JsonValue(m_settings.folderSidebarWidth)},
        {"messageListWidth", JsonValue(m_settings.messageListWidth)},
        {"showBodyPreview", JsonValue(m_settings.showBodyPreview)},
        {"folderMode", JsonValue(m_settings.folderMode)},
        {"undoSendDelaySeconds", JsonValue(m_settings.undoSendDelaySeconds)},
        {"blockRemoteImages", JsonValue(m_settings.blockRemoteImages)},
    });

    std::ofstream out(m_configPath, std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    out << obj.serialize(false) << '\n';
    return out.good();
}

} // namespace pelliper::core
