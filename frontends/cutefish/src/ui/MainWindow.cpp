#include "ui/MainWindow.h"

#include <ui/button.h>
#include <ui/color_id.h>
#include <ui/layout.h>
#include <ui/sidebar_divider.h>
#include <ui/window_header.h>

namespace pelliper::ui {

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

    m_statusLabel = headerContent->addChild<cutefish::ui::Label>(m_client.statusText());
    m_statusLabel->setFontSize(12);
    m_statusLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    m_statusLabel->setMovesWindow(true);
    m_statusLabel->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

    headerContent->addStretch(1);

    m_searchField = headerContent->addChild<cutefish::ui::SearchField>("Search mail…");
    m_searchField->setLayoutHints({
        .alignment = cutefish::ui::Alignment::Center,
        .preferredWidth = 260,
    });
    m_searchField->onAccepted = [this]() {
        m_state.searchMessages(m_searchField->text(), true);
    };
    m_searchField->onTextEdited = [this]() {
        if (m_searchField->text().empty()) {
            m_state.searchMessages({}, false);
        }
    };

    auto* composeBtn = headerContent->addChild<cutefish::ui::Button>("Compose");
    composeBtn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    composeBtn->onClicked = [this]() {
        if (!m_composerDialog) {
            m_composerDialog = std::make_unique<ComposerDialog>(m_state, &m_window);
        }
        m_composerDialog->openNew();
    };

    auto* syncBtn = headerContent->addChild<cutefish::ui::Button>("Sync");
    syncBtn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    syncBtn->onClicked = [this]() {
        m_state.refreshAccounts();
        m_state.refreshFolders();
        if (m_folderSidebar && m_folderSidebar->selectedFolderId() > 0) {
            m_state.loadMessages(m_folderSidebar->selectedFolderId());
        }
    };

    auto* settingsBtn = headerContent->addChild<cutefish::ui::Button>("Settings");
    settingsBtn->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    settingsBtn->onClicked = [this]() {
        if (!m_settingsDialog) {
            m_settingsDialog = std::make_unique<SettingsDialog>(m_state, m_settings, &m_window);
            m_settingsDialog->onAddAccountRequested = [this]() {
                if (!m_accountSetupDialog) {
                    m_accountSetupDialog = std::make_unique<AccountSetupDialog>(m_state, &m_window);
                }
                m_accountSetupDialog->open();
            };
            m_settingsDialog->onSettingsChanged = [this]() {
                m_threadListPane->reload();
            };
        }
        m_settingsDialog->open();
    };

    // 3-pane split body
    auto* splitRow = rootPtr->addChild<cutefish::ui::Row>();
    splitRow->setLayoutHints({.fillWidth = true, .fillHeight = true});

    // Pane 1: Folder Sidebar
    m_folderSidebar = splitRow->addChild<FolderSidebar>(m_state);
    m_folderSidebar->setLayoutHints({
        .fillHeight = true,
        .preferredWidth = static_cast<double>(m_settings.data().folderSidebarWidth),
    });

    auto* folderDivider = splitRow->addChild<cutefish::ui::SidebarDivider>(160, 360, 220);
    folderDivider->setSidebarWidth(static_cast<double>(m_settings.data().folderSidebarWidth));
    folderDivider->setLayoutHints({.fillHeight = true});
    folderDivider->onResized = [this, splitRow](double width) {
        auto hints = m_folderSidebar->layoutHints();
        hints.preferredWidth = width;
        m_folderSidebar->setLayoutHints(hints);
        splitRow->requestLayout();
    };
    folderDivider->onFinished = [this](double width) {
        m_settings.data().folderSidebarWidth = static_cast<int>(width);
        m_settings.save();
    };

    // Pane 2: Thread List
    m_threadListPane = splitRow->addChild<ThreadListPane>(m_state, m_settings);
    m_threadListPane->setLayoutHints({
        .fillHeight = true,
        .preferredWidth = static_cast<double>(m_settings.data().messageListWidth),
    });

    auto* threadDivider = splitRow->addChild<cutefish::ui::SidebarDivider>(260, 560, 360);
    threadDivider->setSidebarWidth(static_cast<double>(m_settings.data().messageListWidth));
    threadDivider->setLayoutHints({.fillHeight = true});
    threadDivider->onResized = [this, splitRow](double width) {
        auto hints = m_threadListPane->layoutHints();
        hints.preferredWidth = width;
        m_threadListPane->setLayoutHints(hints);
        splitRow->requestLayout();
    };
    threadDivider->onFinished = [this](double width) {
        m_settings.data().messageListWidth = static_cast<int>(width);
        m_settings.save();
    };

    // Pane 3: Message View
    m_messageViewPane = splitRow->addChild<MessageViewPane>(m_state);
    m_messageViewPane->setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_window.setContentView(std::move(root));

    // Wire callbacks
    m_client.onStatusChanged = [this](const std::string& status) {
        if (m_statusLabel) {
            m_statusLabel->setText(status);
        }
    };

    m_folderSidebar->onFolderSelected = [this](int64_t folderId) {
        m_state.loadMessages(folderId);
    };

    m_threadListPane->onMessageSelected = [this](int64_t accountId, int64_t messageId) {
        m_state.openMessage(accountId, messageId);
    };

    m_state.onFoldersChanged = [this]() {
        m_folderSidebar->reload();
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

void MainWindow::show()
{
    m_window.show();
}

} // namespace pelliper::ui
