#pragma once

#include "core/AppState.h"
#include "core/SettingsStore.h"
#include "core/UnixSocketClient.h"
#include "ui/AccountSetupDialog.h"
#include "ui/ComposerDialog.h"
#include "ui/FolderSidebar.h"
#include "ui/MessageViewPane.h"
#include "ui/SettingsDialog.h"
#include "ui/ThreadListPane.h"

#include <ui/label.h>
#include <ui/search_field.h>
#include <ui/window.h>

#include <memory>

namespace pelliper::ui {

class MainWindow
{
public:
    MainWindow(core::UnixSocketClient& client,
               core::AppState& state,
               core::SettingsStore& settings);

    void show();
    cutefish::ui::Window& window() { return m_window; }

private:
    core::UnixSocketClient& m_client;
    core::AppState& m_state;
    core::SettingsStore& m_settings;

    cutefish::ui::Window m_window;
    cutefish::ui::Label* m_statusLabel = nullptr;
    cutefish::ui::SearchField* m_searchField = nullptr;
    FolderSidebar* m_folderSidebar = nullptr;
    ThreadListPane* m_threadListPane = nullptr;
    MessageViewPane* m_messageViewPane = nullptr;

    std::unique_ptr<ComposerDialog> m_composerDialog;
    std::unique_ptr<AccountSetupDialog> m_accountSetupDialog;
    std::unique_ptr<SettingsDialog> m_settingsDialog;
};

} // namespace pelliper::ui
