#include "ui/FolderSidebar.h"

#include <ui/color_id.h>
#include <ui/color_provider.h>
#include <ui/label.h>
#include <ui/painter.h>

#include <string>

namespace pelliper::ui {

namespace {

class FolderRowView : public cutefish::ui::Row
{
public:
    FolderRowView()
    {
        setSpacing(8);
        setMargins({12, 6, 12, 6});

        m_nameLabel = addChild<cutefish::ui::Label>();
        m_nameLabel->setElide(cutefish::ui::Label::Elide::Right);
        m_nameLabel->setLayoutHints({.fillWidth = true, .alignment = cutefish::ui::Alignment::Center});

        m_unreadLabel = addChild<cutefish::ui::Label>();
        m_unreadLabel->setFontSize(12);
        m_unreadLabel->setLayoutHints({.alignment = cutefish::ui::Alignment::Center});
    }

    void bind(const core::FolderInfo& folder, bool selected)
    {
        m_selected = selected;
        m_nameLabel->setText(folder.name.empty() ? folder.fullPath : folder.name);
        m_nameLabel->setWeight(folder.unreadCount > 0 ? 600 : 400);
        m_unreadLabel->setVisible(folder.unreadCount > 0);
        if (folder.unreadCount > 0) {
            m_unreadLabel->setText(std::to_string(folder.unreadCount));
        }

        if (selected) {
            m_nameLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
            m_unreadLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::HighlightedText));
        } else {
            m_nameLabel->setColor(std::nullopt);
            m_unreadLabel->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
        }
        requestPaint();
    }

    bool acceptsPointer() const override { return true; }
    std::function<void()> onActivated;

protected:
    void paint(cutefish::ui::Painter& painter) override
    {
        if (m_selected) {
            const auto& colors = cutefish::ui::ColorProvider::current();
            const cutefish::ui::RectF r = localRect();
            painter.drawRoundedRect({4, 2, r.width - 8, r.height - 4}, {.radius = 6},
                                    colors.get(cutefish::ui::ColorId::Highlight));
        }
        cutefish::ui::Row::paint(painter);
    }

    void pointerPress(const cutefish::ui::PointerEvent&) override
    {
        if (onActivated) {
            onActivated();
        }
    }

private:
    cutefish::ui::Label* m_nameLabel = nullptr;
    cutefish::ui::Label* m_unreadLabel = nullptr;
    bool m_selected = false;
};

} // namespace

FolderSidebar::FolderSidebar(core::AppState& state)
    : m_state(state)
{
    auto* header = addChild<cutefish::ui::Label>("Folders");
    header->setFontSize(12);
    header->setWeight(600);
    header->setColor(cutefish::ui::ColorRecipe(cutefish::ui::ColorId::DisabledText));
    header->setLayoutHints({.fillWidth = true, .margins = {12, 10, 12, 4}});

    m_listView = addChild<cutefish::ui::ListView>();
    m_listView->setRowHeight(34);
    m_listView->setMargins({0, 4, 0, 8});
    m_listView->setLayoutHints({.fillWidth = true, .fillHeight = true});

    m_listView->createItem = []() {
        return std::make_unique<FolderRowView>();
    };

    m_listView->bindItem = [this](cutefish::ui::View* view, size_t row) {
        if (row >= m_state.folders().size()) {
            return;
        }
        auto* item = static_cast<FolderRowView*>(view);
        const auto& folder = m_state.folders()[row];
        item->bind(folder, folder.id == m_selectedFolderId);
        item->onActivated = [this, folderId = folder.id]() {
            m_selectedFolderId = folderId;
            m_listView->reload();
            if (onFolderSelected) {
                onFolderSelected(folderId);
            }
        };
    };
}

void FolderSidebar::reload()
{
    const auto& folders = m_state.folders();
    if (m_selectedFolderId == 0 && !folders.empty()) {
        m_selectedFolderId = folders.front().id;
        if (onFolderSelected) {
            onFolderSelected(m_selectedFolderId);
        }
    }
    m_listView->setRowCount(folders.size());
    m_listView->reload();
}

void FolderSidebar::paint(cutefish::ui::Painter& painter)
{
    const auto& colors = cutefish::ui::ColorProvider::current();
    painter.fillRect(localRect(), colors.get(cutefish::ui::ColorId::SecondBackground));
    cutefish::ui::Column::paint(painter);
}

} // namespace pelliper::ui
