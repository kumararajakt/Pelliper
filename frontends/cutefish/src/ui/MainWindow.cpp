#include "ui/MainWindow.h"

#include <base/event_loop.h>
#include <ui/color_id.h>
#include <ui/dialog_window.h>
#include <ui/icon.h>
#include <ui/sidebar_divider.h>
#include <ui/window_header.h>

namespace pelliper::ui {

namespace {

class TrayItemView : public cutefish::ui::Row
{
public:
    explicit TrayItemView(cutefish::ui::Icon* icon, cutefish::ui::Label* label)
        : m_icon(icon)
        , m_label(label)
    {
        setSpacing(4);
        setMargins({6, 0, 6, 0});
        addChild(std::unique_ptr<cutefish::ui::View>(m_icon));
        addChild(std::unique_ptr<cutefish::ui::View>(m_label));
    }

    bool acceptsPointer() const override { return true; }
    std::function<void(bool secondary)> onPressed;

protected:
    void pointerPress(const cutefish::ui::PointerEvent& event) override
    {
        if (onPressed) {
            onPressed(event.button == cutefish::ui::MouseButton::Right);
        }
    }

private:
    cutefish::ui::Icon* m_icon = nullptr;
    cutefish::ui::Label* m_label = nullptr;
};

} // namespace

MainWindow::MainWindow(core::UnixSocketClient& client,
                       core::AppState& state,
                       core::SettingsStore& settings)
    : m_client(client)
    , m_state(state)
    , m_settings(settings)
{
    m_window.setTitle("Pelliper");
    m_window.setMinimumSize({720, 480});
    m_window.resize({
        static_cast<double>(m_settings.data().windowWidth),
        static_cast<double>(m_settings.data().windowHeight),
    });
    m_window.setRestoresSize("pelliper");

    auto root = std::make_unique<cutefish::ui::Column>();
    auto* rootPtr = root.get();

    // Header bar
    auto* header = rootPtr->addChild<cutefish::ui::WindowHeader>(44);
    header->setLayoutHints({.fillWidth = true});

    auto* headerContent = header->setContent<cutefish::ui::Row>();
    headerContent->setSpacing(10);
    headerContent->setMargins({8, 0, 12, 0});

    auto* titleLabel = headerContent->addChild<cutefish::ui::Label>("Pelliper");
    titleLabel->setFontSize(14);
    titleLabel->setWeight(600);
    titleLabel->setMovesWindow(true);
    titleLabel->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

    headerContent->addStretch(1);

    m_composeBtn = headerContent->addChild<cutefish::ui::Button>("Compose");
    m_composeBtn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    m_composeBtn->onClicked = [this]() {
        openComposer();
    };

    auto* settingsBtn = headerContent->addChild<cutefish::ui::Button>("Settings");
    settingsBtn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    settingsBtn->onClicked = [this]() {
        openSettings();
    };

    // Welcome page (shown when no accounts are configured, matching WelcomePage.qml)
    m_welcomePage = rootPtr->addChild<cutefish::ui::Column>();
    m_welcomePage->setSpacing(12);
    m_welcomePage->setLayoutHints({.fillWidth = true, .fillHeight = true});
    m_welcomePage->addStretch(1);

    auto* welcomeTitle = m_welcomePage->addChild<cutefish::ui::Label>("Welcome to Pelliper");
    welcomeTitle->setFontSize(22);
    welcomeTitle->setWeight(600);
    welcomeTitle->setTextAlignment(cutefish::ui::Label::TextAlignment::Center);
    welcomeTitle->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

    auto* welcomeSubtitle = m_welcomePage->addChild<cutefish::ui::Label>("Add an email account to get started.");
    welcomeSubtitle->setFontSize(13);
    welcomeSubtitle->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    welcomeSubtitle->setTextAlignment(cutefish::ui::Label::TextAlignment::Center);
    welcomeSubtitle->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

    auto* addAccountBtn = m_welcomePage->addChild<cutefish::ui::DialogButton>("Add Account", true);
    addAccountBtn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center, .margins = {0, 8, 0, 0}});
    addAccountBtn->onClicked = [this]() {
        openAccountSetup();
    };

    m_welcomePage->addStretch(1);

    // 3-pane split body (shown when at least one account exists)
    m_splitRow = rootPtr->addChild<cutefish::ui::Row>();
    m_splitRow->setLayoutHints({.fillWidth = true, .fillHeight = true});

    // Pane 1: Folder Sidebar
    m_folderSidebar = m_splitRow->addChild<FolderSidebar>(m_state);
    m_folderSidebar->setFolderMode(m_settings.data().folderMode);
    m_folderSidebar->setLayoutHints({
        .fillHeight = true,
        .preferredWidth = static_cast<double>(m_settings.data().folderSidebarWidth),
    });

    auto* folderDivider = m_splitRow->addChild<cutefish::ui::SidebarDivider>(160, 360, 220);
    folderDivider->setSidebarWidth(static_cast<double>(m_settings.data().folderSidebarWidth));
    folderDivider->setLayoutHints({.fillHeight = true});
    folderDivider->onResized = [this](double width) {
        auto hints = m_folderSidebar->layoutHints();
        hints.preferredWidth = width;
        m_folderSidebar->setLayoutHints(hints);
        m_splitRow->requestLayout();
    };
    folderDivider->onFinished = [this](double width) {
        m_settings.data().folderSidebarWidth = static_cast<int>(width);
        m_settings.save();
    };

    // Pane 2: Thread List
    m_threadListPane = m_splitRow->addChild<ThreadListPane>(m_state, m_settings);
    m_threadListPane->setLayoutHints({
        .fillHeight = true,
        .preferredWidth = static_cast<double>(m_settings.data().messageListWidth),
    });

    auto* threadDivider = m_splitRow->addChild<cutefish::ui::SidebarDivider>(260, 560, 360);
    threadDivider->setSidebarWidth(static_cast<double>(m_settings.data().messageListWidth));
    threadDivider->setLayoutHints({.fillHeight = true});
    threadDivider->onResized = [this](double width) {
        auto hints = m_threadListPane->layoutHints();
        hints.preferredWidth = width;
        m_threadListPane->setLayoutHints(hints);
        m_splitRow->requestLayout();
    };
    threadDivider->onFinished = [this](double width) {
        m_settings.data().messageListWidth = static_cast<int>(width);
        m_settings.save();
    };

    // Pane 3: Message View
    m_messageViewPane = m_splitRow->addChild<MessageViewPane>(m_state);
    m_messageViewPane->setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_window.setContentView(std::move(root));
    setupMainMenu();
    setupStatusItem();
    updateAccountViewState();

    // Wire callbacks
    m_folderSidebar->onFolderSelected = [this](int64_t folderId,
                                               const std::string& role,
                                               const std::string& title) {
        m_threadListPane->setFolderTitle(title);
        if (folderId > 0) {
            m_state.loadMessages(folderId);
        } else if (!role.empty()) {
            m_state.loadMessagesByRole(role);
        }
    };

    m_threadListPane->onMessageSelected = [this](int64_t accountId, int64_t messageId) {
        m_state.openMessage(accountId, messageId);
    };

    m_state.onAccountsChanged = [this]() {
        updateAccountViewState();
    };

    m_state.onFoldersChanged = [this]() {
        m_folderSidebar->reload();
        updateTrayUnreadCount();
    };

    m_state.onMessagesChanged = [this]() {
        m_threadListPane->reload();
    };

    m_state.onActiveMessageChanged = [this]() {
        m_messageViewPane->reload();
    };

    m_messageViewPane->onReplyRequested = [this](const core::MessageDetail& msg, bool replyAll) {
        if (!m_composerDialog) {
            m_composerDialog = std::make_unique<ComposerDialog>(m_state, &m_window);
        }
        m_composerDialog->openReply(msg, replyAll);
    };

    m_messageViewPane->onForwardRequested = [this](const core::MessageDetail& msg) {
        if (!m_composerDialog) {
            m_composerDialog = std::make_unique<ComposerDialog>(m_state, &m_window);
        }
        m_composerDialog->openForward(msg);
    };
}

void MainWindow::setupMainMenu()
{
    m_mainMenu = std::make_unique<cutefish::ui::Menu>();

    // File menu
    m_fileMenu = m_mainMenu->addSubmenu("File");
    m_newMsgMenuIndex = m_fileMenu->addItem("New Message…", [this]() { openComposer(); }, "Ctrl+N");
    m_fileMenu->setItemIcon(m_newMsgMenuIndex, "mail-message-new");

    const size_t addAccIdx = m_fileMenu->addItem("Add Account…", [this]() { openAccountSetup(); });
    m_fileMenu->setItemIcon(addAccIdx, "list-add-user");

    const size_t settingsIdx = m_fileMenu->addItem("Settings…", [this]() { openSettings(); }, "Ctrl+,");
    m_fileMenu->setItemIcon(settingsIdx, "configure");

    m_fileMenu->addSeparator();

    const size_t quitIdx = m_fileMenu->addItem("Quit", []() {
        if (auto* loop = cutefish::base::EventLoop::current()) {
            loop->quit(0);
        }
    }, "Ctrl+Q");
    m_fileMenu->setItemIcon(quitIdx, "application-exit");

    // View menu
    auto* viewMenu = m_mainMenu->addSubmenu("View");
    m_folderModesMenu = viewMenu->addSubmenu("Folder Modes");
    m_unifiedMenuIndex = m_folderModesMenu->addItem("Unified", [this]() {
        m_settings.data().folderMode = "unified";
        m_settings.save();
        m_folderSidebar->setFolderMode("unified");
        m_folderModesMenu->setItemChecked(m_unifiedMenuIndex, true);
        m_folderModesMenu->setItemChecked(m_allFoldersMenuIndex, false);
    });
    m_allFoldersMenuIndex = m_folderModesMenu->addItem("All Folders", [this]() {
        m_settings.data().folderMode = "all";
        m_settings.save();
        m_folderSidebar->setFolderMode("all");
        m_folderModesMenu->setItemChecked(m_unifiedMenuIndex, false);
        m_folderModesMenu->setItemChecked(m_allFoldersMenuIndex, true);
    });
    const bool isUnified = (m_settings.data().folderMode != "all");
    m_folderModesMenu->setItemChecked(m_unifiedMenuIndex, isUnified);
    m_folderModesMenu->setItemChecked(m_allFoldersMenuIndex, !isUnified);

    // Help menu
    auto* helpMenu = m_mainMenu->addSubmenu("Help");
    const size_t aboutIdx = helpMenu->addItem("About Pelliper", [this]() { openAbout(); });
    helpMenu->setItemIcon(aboutIdx, "help-about");

    m_window.setMainMenu(m_mainMenu.get());
}

void MainWindow::setupStatusItem()
{
    if (!cutefish::ui::StatusItem::isSupported()) {
        return;
    }

    cutefish::ui::Icon::registerGlyph(
        "pelliper-mail",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M2 3.5A1.5 1.5 0 0 1 3.5 2h9A1.5 1.5 0 0 1 14 3.5v9a1.5 1.5 0 0 1-1.5 1.5h-9A1.5 1.5 0 0 1 2 12.5v-9zm1.2.2L8 7.3l4.8-3.6H3.2zm-.2 1.4v7.4c0 .3.2.5.5.5h9c.3 0 .5-.2.5-.5V5.1L8.4 8.55a.7.7 0 0 1-.8 0L3 5.1z"/></svg>)");

    m_trayMenu = std::make_unique<cutefish::ui::Menu>();
    m_trayMenu->addItem("Open Pelliper", [this]() {
        m_window.show();
    });
    m_trayNewMsgIndex = m_trayMenu->addItem("New Message…", [this]() {
        m_window.show();
        openComposer();
    });
    m_trayMenu->addSeparator();
    m_trayMenu->addItem("Quit", []() {
        if (auto* loop = cutefish::base::EventLoop::current()) {
            loop->quit(0);
        }
    });

    m_statusItem = std::make_unique<cutefish::ui::StatusItem>();
    m_statusItem->setIdentifier("com.pelliper.PelliperCutefish");

    auto* icon = new cutefish::ui::Icon("pelliper-mail", 16);
    icon->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

    m_trayUnreadLabel = new cutefish::ui::Label();
    m_trayUnreadLabel->setFontSize(12);
    m_trayUnreadLabel->setWeight(600);
    m_trayUnreadLabel->setVisible(false);
    m_trayUnreadLabel->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

    auto trayView = std::make_unique<TrayItemView>(icon, m_trayUnreadLabel);
    auto* trayViewPtr = trayView.get();

    auto updateColors = [this, icon]() {
        if (!m_statusItem) {
            return;
        }
        const auto fg = m_statusItem->foregroundColor();
        icon->setColor(cutefish::ui::ColorRecipe(fg));
        if (m_trayUnreadLabel) {
            m_trayUnreadLabel->setColor(cutefish::ui::ColorRecipe(fg));
        }
    };
    updateColors();

    m_statusItem->onAppearanceChanged = updateColors;
    trayViewPtr->onPressed = [this](bool secondary) {
        if (secondary) {
            m_trayMenu->popupAt(&m_statusItem->window(), {0, m_statusItem->height()});
        } else {
            m_window.show();
        }
    };

    m_statusItem->setContentView(std::move(trayView));
    m_statusItem->setWidth(28);
    m_statusItem->show();

    m_window.onCloseRequested = [this]() {
        m_window.minimize();
    };
}

void MainWindow::updateTrayUnreadCount()
{
    if (!m_statusItem || !m_trayUnreadLabel) {
        return;
    }
    int inboxUnread = 0;
    for (const auto& folder : m_state.folders()) {
        if (folder.role == "inbox") {
            inboxUnread += folder.unreadCount;
        }
    }
    if (inboxUnread > 0) {
        const std::string text = std::to_string(inboxUnread);
        m_trayUnreadLabel->setText(text);
        m_trayUnreadLabel->setVisible(true);
        m_statusItem->setWidth(32.0 + text.size() * 7.5);
    } else {
        m_trayUnreadLabel->setVisible(false);
        m_statusItem->setWidth(28);
    }
}

void MainWindow::updateAccountViewState()
{
    const bool hasAccounts = !m_state.accounts().empty();
    m_welcomePage->setVisible(!hasAccounts);
    m_splitRow->setVisible(hasAccounts);
    m_composeBtn->setVisible(hasAccounts);
    if (m_fileMenu) {
        m_fileMenu->setItemVisible(m_newMsgMenuIndex, hasAccounts);
        m_fileMenu->setItemEnabled(m_newMsgMenuIndex, hasAccounts);
    }
    if (m_trayMenu) {
        m_trayMenu->setItemVisible(m_trayNewMsgIndex, hasAccounts);
        m_trayMenu->setItemEnabled(m_trayNewMsgIndex, hasAccounts);
    }
    if (m_window.contentView()) {
        m_window.contentView()->requestLayout();
    }
}

void MainWindow::openAccountSetup()
{
    if (!m_accountSetupDialog) {
        m_accountSetupDialog = std::make_unique<AccountSetupDialog>(m_state, &m_window);
    }
    m_accountSetupDialog->open();
}

void MainWindow::openComposer()
{
    if (!m_composerDialog) {
        m_composerDialog = std::make_unique<ComposerDialog>(m_state, &m_window);
    }
    m_composerDialog->openNew();
}

void MainWindow::openSettings()
{
    if (!m_settingsDialog) {
        m_settingsDialog = std::make_unique<SettingsDialog>(m_state, m_settings, &m_window);
        m_settingsDialog->onAddAccountRequested = [this]() {
            openAccountSetup();
        };
        m_settingsDialog->onSettingsChanged = [this]() {
            m_threadListPane->reload();
        };
    }
    m_settingsDialog->open();
}

void MainWindow::openAbout()
{
    if (!m_aboutDialog) {
        m_aboutDialog = std::make_unique<cutefish::ui::AboutDialog>(&m_window);
        m_aboutDialog->setName("Pelliper");
        m_aboutDialog->setDescription("Fast, offline-first desktop email client powered by pelliper-daemon.");
        m_aboutDialog->setIconSource("mail-client");
    }
    m_aboutDialog->show();
}

void MainWindow::show()
{
    m_window.show();
}

} // namespace pelliper::ui
