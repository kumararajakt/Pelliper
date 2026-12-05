#include "ui/MainWindow.h"

#include <base/event_loop.h>
#include <ui/color_id.h>
#include <ui/color_provider.h>
#include <ui/dialog_window.h>
#include <ui/icon.h>
#include <ui/painter.h>
#include <ui/sidebar_divider.h>
#include <ui/window_header.h>

namespace pelliper::ui {

namespace {

class TrayItemView : public cutefish::ui::Row
{
public:
    explicit TrayItemView(cutefish::ui::Icon* icon)
        : m_icon(icon)
    {
        setMargins({6, 0, 6, 0});
        addChild(std::unique_ptr<cutefish::ui::View>(m_icon));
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
};

class HeaderBarRow : public cutefish::ui::Row
{
public:
    HeaderBarRow() = default;

    void setPaneViews(cutefish::ui::WindowHeader* header,
                      cutefish::ui::View* pane1,
                      cutefish::ui::View* pane2,
                      cutefish::ui::Label* folderLabel,
                      cutefish::ui::View* selectBtn,
                      cutefish::ui::View* searchBtn,
                      cutefish::ui::View* composeBtn,
                      const core::SettingsStore* settings,
                      bool* showSplits)
    {
        m_header = header;
        m_pane1 = pane1;
        m_pane2 = pane2;
        m_folderLabel = folderLabel;
        m_selectBtn = selectBtn;
        m_searchBtn = searchBtn;
        m_composeBtn = composeBtn;
        m_settings = settings;
        m_showSplits = showSplits;
    }

protected:
    void layout() override
    {
        cutefish::ui::Row::layout();
        if (m_showSplits && *m_showSplits) {
            const auto [x1, x2] = splitPositions();
            const double h = localRect().height;
            if (m_folderLabel) {
                const double availW = std::max(40.0, x2 - x1 - 90.0);
                m_folderLabel->setVisible(true);
                m_folderLabel->setGeometry({x1 + 14.0, 0, availW, h});
            }
            if (m_selectBtn) {
                m_selectBtn->setVisible(true);
                m_selectBtn->setGeometry({x2 - 72.0, (h - 32.0) * 0.5, 32.0, 32.0});
            }
            if (m_searchBtn) {
                m_searchBtn->setVisible(true);
                m_searchBtn->setGeometry({x2 - 38.0, (h - 32.0) * 0.5, 32.0, 32.0});
            }
            if (m_composeBtn) {
                m_composeBtn->setVisible(true);
                m_composeBtn->setGeometry({x2 + 12.0, (h - 32.0) * 0.5, 32.0, 32.0});
            }
        } else {
            if (m_folderLabel) {
                m_folderLabel->setVisible(false);
            }
            if (m_selectBtn) {
                m_selectBtn->setVisible(false);
            }
            if (m_searchBtn) {
                m_searchBtn->setVisible(false);
            }
            if (m_composeBtn) {
                m_composeBtn->setVisible(false);
            }
        }
    }

    void paint(cutefish::ui::Painter& painter) override
    {
        cutefish::ui::Row::paint(painter);
        const auto& colors = cutefish::ui::ColorProvider::current();
        const cutefish::ui::RectF r = localRect();
        painter.fillRect({0, r.height - 1, r.width, 1}, colors.get(cutefish::ui::ColorId::HeaderSeparator));

        if (m_showSplits && *m_showSplits) {
            const auto [x1, x2] = splitPositions();
            if (x1 > 0 && x1 < r.width) {
                painter.fillRect({x1, 0, 1, r.height}, colors.get(cutefish::ui::ColorId::Separator));
            }
            if (x2 > 0 && x2 < r.width) {
                painter.fillRect({x2, 0, 1, r.height}, colors.get(cutefish::ui::ColorId::Separator));
            }
        }
    }

private:
    std::pair<double, double> splitPositions() const
    {
        if (m_pane1 && m_pane2 && m_pane1->localRect().width > 0 && m_pane2->localRect().width > 0) {
            const double originX = mapToWindow({0, 0}).x;
            const double x1 = m_pane1->mapToWindow({m_pane1->localRect().width - 1, 0}).x - originX;
            const double x2 = m_pane2->mapToWindow({m_pane2->localRect().width - 1, 0}).x - originX;
            return {x1, x2};
        }
        const double inset = m_header ? m_header->leadingInset() : 0.0;
        const double w1 = m_settings ? static_cast<double>(m_settings->data().folderSidebarWidth) : 220.0;
        const double w2 = m_settings ? static_cast<double>(m_settings->data().messageListWidth) : 360.0;
        return {w1 - inset - 1.0, w1 + cutefish::ui::SidebarDivider::kWidth + w2 - inset - 1.0};
    }

    cutefish::ui::WindowHeader* m_header = nullptr;
    cutefish::ui::View* m_pane1 = nullptr;
    cutefish::ui::View* m_pane2 = nullptr;
    cutefish::ui::Label* m_folderLabel = nullptr;
    cutefish::ui::View* m_selectBtn = nullptr;
    cutefish::ui::View* m_searchBtn = nullptr;
    cutefish::ui::View* m_composeBtn = nullptr;
    const core::SettingsStore* m_settings = nullptr;
    bool* m_showSplits = nullptr;
};

void registerToolbarGlyphs()
{
    static bool registered = false;
    if (registered) {
        return;
    }
    registered = true;

    using cutefish::ui::Icon;
    Icon::registerGlyph(
        "am-compose",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M12.8 1.6a1.4 1.4 0 0 1 1.6 1.6l-.4.4-2-2 .4-.4zM11.2 2.4l2 2-5.8 5.8-2.2.2.2-2.2 5.8-5.8zM3.5 3A1.5 1.5 0 0 0 2 4.5v8A1.5 1.5 0 0 0 3.5 14h8a1.5 1.5 0 0 0 1.5-1.5V8.8h-1.2v3.7c0 .2-.1.3-.3.3h-8a.3.3 0 0 1-.3-.3v-8c0-.2.1-.3.3-.3h3.7V3H3.5z"/></svg>)");
    Icon::registerGlyph(
        "am-select",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M3 2.5A1.5 1.5 0 0 0 1.5 4v8A1.5 1.5 0 0 0 3 13.5h10a1.5 1.5 0 0 0 1.5-1.5V4A1.5 1.5 0 0 0 13 2.5H3zm0 1.2h10c.2 0 .3.1.3.3v8c0 .2-.1.3-.3.3H3a.3.3 0 0 1-.3-.3V4c0-.2.1-.3.3-.3zm4.1 6.7l4.1-4.1-.85-.85L7.1 8.7 5.55 7.15l-.85.85 2.4 2.4z"/></svg>)");
    Icon::registerGlyph(
        "am-search",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M6.8 2a4.8 4.8 0 1 0 3 8.5l3.3 3.3.9-.9-3.3-3.3A4.8 4.8 0 0 0 6.8 2zm0 1.2a3.6 3.6 0 1 1 0 7.2 3.6 3.6 0 0 1 0-7.2z"/></svg>)");
    Icon::registerGlyph(
        "am-unread",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M2 3.5A1.5 1.5 0 0 1 3.5 2h9A1.5 1.5 0 0 1 14 3.5v9a1.5 1.5 0 0 1-1.5 1.5h-9A1.5 1.5 0 0 1 2 12.5v-9zm1.2.2L8 7.3l4.8-3.6H3.2zm-.2 1.4v7.4c0 .3.2.5.5.5h9c.3 0 .5-.2.5-.5V5.1L8.4 8.55a.7.7 0 0 1-.8 0L3 5.1z"/></svg>)");
    Icon::registerGlyph(
        "am-archive",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M2 3h12v3H2V3zm1.2 1.2v.6h9.6v-.6H3.2zM3 7h10v6a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V7zm1.2 1.2v4.6h7.6V8.2H4.2zM6 9.5h4v1.2H6V9.5z"/></svg>)");
    Icon::registerGlyph(
        "am-trash",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M6 2h4l.6 1H13v1.2H3V3h2.4L6 2zm-2 3.2h8v8.3a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V5.2zm1.2 1.2v6.9h5.6V6.4H5.2zm1.6 1.2h1.2v4.5H6.8V7.6zm2.4 0h1.2v4.5H9.2V7.6z"/></svg>)");
    Icon::registerGlyph(
        "am-reply",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M6.5 3.2L1.8 7.5l4.7 4.3V9.1c3.2 0 5.4 1 7 3.4-.5-3.4-2.5-6.2-7-6.8V3.2z"/></svg>)");
    Icon::registerGlyph(
        "am-reply-all",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M5.2 3.2L1 7l4.2 3.8V9.2L2.8 7l2.4-2.2V3.2zm3.6 0L4.5 7l4.3 3.8V8.4c2.8 0 4.6.9 6 3.1-.4-3-2.1-5.5-6-6V3.2z"/></svg>)");
    Icon::registerGlyph(
        "am-forward",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M9.5 3.2v2.5c-4.5.6-6.5 3.4-7 6.8 1.6-2.4 3.8-3.4 7-3.4v2.7l4.7-4.3-4.7-4.3z"/></svg>)");
    Icon::registerGlyph(
        "am-flag",
        R"(<svg viewBox="0 0 16 16"><path fill="currentColor" d="M3 2h1.2v12H3V2zm1.5.5h8.2l-1.8 3.2 1.8 3.3H4.5V2.5z"/></svg>)");
}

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
    registerToolbarGlyphs();

    auto root = std::make_unique<cutefish::ui::Column>();
    auto* rootPtr = root.get();

    // Header bar
    auto* header = rootPtr->addChild<cutefish::ui::WindowHeader>(44);
    header->setLayoutHints({.fillWidth = true});

    auto* headerContent = header->setContent<HeaderBarRow>();
    headerContent->setSpacing(6);
    headerContent->setMargins({8, 0, 12, 0});

    auto makeHeaderIcon = [](const char* glyph, const char* tooltip) {
        auto* btn = new cutefish::ui::HeaderButton();
        btn->setGlyph(glyph, 16);
        btn->setToolTip(tooltip);
        btn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
        return btn;
    };

    m_composeBtn = makeHeaderIcon("am-compose", "New Message");
    headerContent->addChild(std::unique_ptr<cutefish::ui::View>(m_composeBtn));
    m_composeBtn->onClicked = [this]() {
        openComposer();
    };

    m_selectBtn = makeHeaderIcon("am-select", "Select Messages");
    headerContent->addChild(std::unique_ptr<cutefish::ui::View>(m_selectBtn));
    m_selectBtn->onClicked = [this]() {
        if (m_threadListPane) {
            m_selectBtn->setChecked(m_threadListPane->toggleSelectionMode());
        }
    };

    m_searchBtn = makeHeaderIcon("am-search", "Search Mail");
    headerContent->addChild(std::unique_ptr<cutefish::ui::View>(m_searchBtn));
    m_searchBtn->onClicked = [this]() {
        if (m_threadListPane) {
            m_threadListPane->toggleSearch();
        }
    };

    headerContent->addStretch(1);

    m_headerFolderLabel = headerContent->addChild<cutefish::ui::Label>("Inbox");
    m_headerFolderLabel->setFontSize(15);
    m_headerFolderLabel->setWeight(700);
    m_headerFolderLabel->setElide(cutefish::ui::Label::Elide::Right);
    m_headerFolderLabel->setVerticallyCentered(true);
    m_headerFolderLabel->setMovesWindow(true);
    m_headerFolderLabel->setVisible(false);

    m_msgActionsRow = headerContent->addChild<cutefish::ui::Row>();
    m_msgActionsRow->setSpacing(4);
    m_msgActionsRow->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    m_msgActionsRow->setVisible(false);

    auto* unreadBtn = makeHeaderIcon("am-unread", "Mark Read / Unread");
    m_msgActionsRow->addChild(std::unique_ptr<cutefish::ui::View>(unreadBtn));
    unreadBtn->onClicked = [this]() {
        const auto& msg = m_state.activeMessage().summary;
        if (msg.id > 0) {
            m_state.setMessageFlags(msg.accountId, msg.id, "is_read", !msg.isRead);
        }
    };

    auto* archiveBtn = makeHeaderIcon("am-archive", "Archive");
    m_msgActionsRow->addChild(std::unique_ptr<cutefish::ui::View>(archiveBtn));
    archiveBtn->onClicked = [this]() {
        const auto& msg = m_state.activeMessage().summary;
        if (msg.id > 0) {
            m_state.archiveMessage(msg.id);
        }
    };

    auto* trashBtn = makeHeaderIcon("am-trash", "Delete");
    m_msgActionsRow->addChild(std::unique_ptr<cutefish::ui::View>(trashBtn));
    trashBtn->onClicked = [this]() {
        const auto& msg = m_state.activeMessage().summary;
        if (msg.id > 0) {
            m_state.deleteMessage(msg.accountId, msg.id);
        }
    };

    auto* replyBtn = makeHeaderIcon("am-reply", "Reply");
    m_msgActionsRow->addChild(std::unique_ptr<cutefish::ui::View>(replyBtn));
    replyBtn->onClicked = [this]() {
        if (m_state.activeMessage().summary.id > 0) {
            if (!m_composerDialog) {
                m_composerDialog = std::make_unique<ComposerDialog>(m_state, &m_window);
            }
            m_composerDialog->openReply(m_state.activeMessage(), false);
        }
    };

    auto* replyAllBtn = makeHeaderIcon("am-reply-all", "Reply All");
    m_msgActionsRow->addChild(std::unique_ptr<cutefish::ui::View>(replyAllBtn));
    replyAllBtn->onClicked = [this]() {
        if (m_state.activeMessage().summary.id > 0) {
            if (!m_composerDialog) {
                m_composerDialog = std::make_unique<ComposerDialog>(m_state, &m_window);
            }
            m_composerDialog->openReply(m_state.activeMessage(), true);
        }
    };

    auto* forwardBtn = makeHeaderIcon("am-forward", "Forward");
    m_msgActionsRow->addChild(std::unique_ptr<cutefish::ui::View>(forwardBtn));
    forwardBtn->onClicked = [this]() {
        if (m_state.activeMessage().summary.id > 0) {
            if (!m_composerDialog) {
                m_composerDialog = std::make_unique<ComposerDialog>(m_state, &m_window);
            }
            m_composerDialog->openForward(m_state.activeMessage());
        }
    };

    m_flagBtn = makeHeaderIcon("am-flag", "Flag / Star");
    m_msgActionsRow->addChild(std::unique_ptr<cutefish::ui::View>(m_flagBtn));
    m_flagBtn->onClicked = [this]() {
        const auto& msg = m_state.activeMessage().summary;
        if (msg.id > 0) {
            m_state.setMessageFlags(msg.accountId, msg.id, "is_starred", !msg.isStarred);
        }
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
    folderDivider->onResized = [this, headerContent](double width) {
        auto hints = m_folderSidebar->layoutHints();
        hints.preferredWidth = width;
        m_folderSidebar->setLayoutHints(hints);
        m_splitRow->requestLayout();
        headerContent->requestLayout();
        headerContent->requestPaint();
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
    threadDivider->onResized = [this, headerContent](double width) {
        auto hints = m_threadListPane->layoutHints();
        hints.preferredWidth = width;
        m_threadListPane->setLayoutHints(hints);
        m_splitRow->requestLayout();
        headerContent->requestLayout();
        headerContent->requestPaint();
    };
    threadDivider->onFinished = [this](double width) {
        m_settings.data().messageListWidth = static_cast<int>(width);
        m_settings.save();
    };

    // Pane 3: Message View
    m_messageViewPane = m_splitRow->addChild<MessageViewPane>(m_state);
    m_messageViewPane->setLayoutHints({.fillWidth = true, .fillHeight = true});

    headerContent->setPaneViews(header, m_folderSidebar, m_threadListPane, m_headerFolderLabel, m_selectBtn, m_searchBtn, m_composeBtn, &m_settings, &m_hasAccounts);

    m_window.setContentView(std::move(root));
    setupMainMenu();
    setupStatusItem();
    updateAccountViewState();

    // Wire callbacks
    m_folderSidebar->onFolderSelected = [this](int64_t folderId,
                                               const std::string& role,
                                               const std::string& title) {
        if (m_headerFolderLabel) {
            m_headerFolderLabel->setText(title.empty() ? "Inbox" : title);
        }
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
    };

    m_state.onMessagesChanged = [this]() {
        m_threadListPane->reload();
    };

    m_state.onActiveMessageChanged = [this]() {
        m_messageViewPane->reload();
        updateMessageToolbar();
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

    auto trayView = std::make_unique<TrayItemView>(icon);
    auto* trayViewPtr = trayView.get();

    auto updateColors = [this, icon]() {
        if (!m_statusItem) {
            return;
        }
        const auto fg = m_statusItem->foregroundColor();
        icon->setColor(cutefish::ui::ColorRecipe(fg));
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

void MainWindow::updateMessageToolbar()
{
    const auto& msg = m_state.activeMessage().summary;
    const bool hasMsg = (msg.id > 0) && !m_state.accounts().empty();
    m_msgActionsRow->setVisible(hasMsg);
    if (hasMsg && m_flagBtn) {
        if (msg.isStarred) {
            m_flagBtn->setGlyphColor(cutefish::ui::Color::fromArgb(0xFFFF9500));
        } else {
            m_flagBtn->setGlyphColor(std::nullopt);
        }
    }
    if (m_window.contentView()) {
        m_window.contentView()->requestLayout();
    }
}

void MainWindow::updateAccountViewState()
{
    const bool hasAccounts = !m_state.accounts().empty();
    m_hasAccounts = hasAccounts;
    m_welcomePage->setVisible(!hasAccounts);
    m_splitRow->setVisible(hasAccounts);
    m_composeBtn->setVisible(hasAccounts);
    m_selectBtn->setVisible(hasAccounts);
    m_searchBtn->setVisible(hasAccounts);
    updateMessageToolbar();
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
