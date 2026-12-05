#pragma once

#include <string>

namespace pelliper::core {

struct CutefishSettings
{
    int windowWidth = 1280;
    int windowHeight = 800;
    int folderSidebarWidth = 220;
    int messageListWidth = 360;
    bool showBodyPreview = true;
    std::string folderMode = "unified"; // "unified" | "all"
    int undoSendDelaySeconds = 5;
    bool blockRemoteImages = true;
};

class SettingsStore
{
public:
    SettingsStore();

    void load();
    bool save() const;

    CutefishSettings& data() { return m_settings; }
    const CutefishSettings& data() const { return m_settings; }
    const std::string& configPath() const { return m_configPath; }

private:
    std::string m_configPath;
    CutefishSettings m_settings;
};

} // namespace pelliper::core
