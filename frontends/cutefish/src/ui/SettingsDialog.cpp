#include "ui/SettingsDialog.h"

#include <base/event_loop.h>
#include <ui/button.h>
#include <ui/color_id.h>
#include <ui/label.h>
#include <ui/window_header.h>

namespace pelliper::ui {

SettingsDialog::SettingsDialog(core::AppState& state,
                               core::SettingsStore& settings,
                               cutefish::ui::Window* parent)
    : m_state(state)
    , m_settings(settings)
    , m_parent(parent)
{
}

void SettingsDialog::closeWindow()
{
    if (auto* loop = cutefish::base::EventLoop::current()) {
        loop->post([this]() {
            m_window.reset();
        });
    } else {
        m_window.reset();
    }
}

void SettingsDialog::ensureWindow()
{
    if (m_window) {
        return;
    }
    m_window = std::make_unique<cutefish::ui::Window>();
    m_window->setTitle("Settings");
    m_window->resize({460, 400});
    m_window->setMinimumSize({380, 320});
    m_window->onCloseRequested = [this]() { closeWindow(); };
    if (m_parent) {
        m_window->setTransientParent(m_parent, true);
    }

    auto root = std::make_unique<cutefish::ui::Column>();
    auto* rootPtr = root.get();

    auto* header = rootPtr->addChild<cutefish::ui::WindowHeader>(40);
    header->setCloseOnly(true);
    header->setLayoutHints({.fillWidth = true});

    auto* headerContent = header->setContent<cutefish::ui::Row>();
    headerContent->setMargins({8, 0, 12, 0});
    auto* title = headerContent->addChild<cutefish::ui::Label>("Settings");
    title->setWeight(600);
    title->setMovesWindow(true);
    title->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});

    auto* body = rootPtr->addChild<cutefish::ui::Column>();
    body->setSpacing(12);
    body->setMargins({16, 12, 16, 16});
    body->setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_previewSwitch = body->addChild<cutefish::ui::Switch>("Show message body preview (Line 3)");
    m_previewSwitch->setChecked(m_settings.data().showBodyPreview);
    m_previewSwitch->onToggled = [this](bool checked) {
        m_settings.data().showBodyPreview = checked;
        m_settings.save();
        if (onSettingsChanged) {
            onSettingsChanged();
        }
    };

    auto* accHeader = body->addChild<cutefish::ui::Row>();
    accHeader->setLayoutHints({.fillWidth = true});
    auto* accTitle = accHeader->addChild<cutefish::ui::Label>("Accounts");
    accTitle->setWeight(600);
    accTitle->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    accHeader->addStretch(1);

    auto* addAccBtn = accHeader->addChild<cutefish::ui::Button>("Add Account…");
    addAccBtn->onClicked = [this]() {
        closeWindow();
        if (onAddAccountRequested) {
            onAddAccountRequested();
        }
    };

    m_accountsBox = body->addChild<cutefish::ui::Column>();
    m_accountsBox->setSpacing(6);
    m_accountsBox->setLayoutHints({.fillWidth = true});

    m_window->setContentView(std::move(root));
}

void SettingsDialog::rebuildAccounts()
{
    while (!m_accountsBox->children().empty()) {
        m_accountsBox->takeChild(m_accountsBox->children().front().get());
    }

    if (m_state.accounts().empty()) {
        auto* empty = m_accountsBox->addChild<cutefish::ui::Label>("No accounts configured.");
        empty->setFontSize(12);
        empty->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
        return;
    }

    for (const auto& acc : m_state.accounts()) {
        auto* row = m_accountsBox->addChild<cutefish::ui::Row>();
        row->setSpacing(8);
        row->setLayoutHints({.fillWidth = true});

        auto* label = row->addChild<cutefish::ui::Label>(
            acc.displayName.empty() ? acc.email : (acc.displayName + " <" + acc.email + ">"));
        label->setLayoutHints({.fillWidth = true, .alignment = cutefish::ui::Alignment::Center});

        auto* removeBtn = row->addChild<cutefish::ui::Button>("Remove");
        removeBtn->onClicked = [this, id = acc.id]() {
            m_state.removeAccount(id, [this](const std::string&) {
                rebuildAccounts();
            });
        };
    }
}

void SettingsDialog::open()
{
    ensureWindow();
    m_previewSwitch->setChecked(m_settings.data().showBodyPreview);
    rebuildAccounts();
    m_window->show();
}

} // namespace pelliper::ui
