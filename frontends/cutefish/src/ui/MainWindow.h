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

#include <ui/about_dialog.h>
#include <ui/button.h>
#include <ui/header_button.h>
#include <ui/label.h>
#include <ui/layout.h>
#include <ui/menu.h>
#include <ui/status_item.h>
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
    void setupMainMenu();
    void setupStatusItem();
    void updateAccountViewState();
    void updateMessageToolbar();
    void openAccountSetup();
    void openComposer();
    void openSettings();
    void openAbout();

    core::UnixSocketClient& m_client;
    core::AppState& m_state;
    core::SettingsStore& m_settings;

    cutefish::ui::Window m_window;
    cutefish::ui::Label* m_headerFolderLabel = nullptr;
    cutefish::ui::HeaderButton* m_composeBtn = nullptr;
    cutefish::ui::HeaderButton* m_selectBtn = nullptr;
    cutefish::ui::HeaderButton* m_searchBtn = nullptr;
    cutefish::ui::Row* m_msgActionsRow = nullptr;
    cutefish::ui::HeaderButton* m_flagBtn = nullptr;
    cutefish::ui::Column* m_welcomePage = nullptr;
    cutefish::ui::Row* m_splitRow = nullptr;
    bool m_hasAccounts = false;

    FolderSidebar* m_folderSidebar = nullptr;
    ThreadListPane* m_threadListPane = nullptr;
    MessageViewPane* m_messageViewPane = nullptr;

    std::unique_ptr<cutefish::ui::Menu> m_mainMenu;
    cutefish::ui::Menu* m_fileMenu = nullptr;
    size_t m_newMsgMenuIndex = 0;
    cutefish::ui::Menu* m_folderModesMenu = nullptr;
    size_t m_unifiedMenuIndex = 0;
    size_t m_allFoldersMenuIndex = 0;

    std::unique_ptr<cutefish::ui::Menu> m_trayMenu;
    size_t m_trayNewMsgIndex = 0;
    std::unique_ptr<cutefish::ui::StatusItem> m_statusItem;

    std::unique_ptr<ComposerDialog> m_composerDialog;
    std::unique_ptr<AccountSetupDialog> m_accountSetupDialog;
    std::unique_ptr<SettingsDialog> m_settingsDialog;
    std::unique_ptr<cutefish::ui::AboutDialog> m_aboutDialog;
};

} // namespace pelliper::ui
