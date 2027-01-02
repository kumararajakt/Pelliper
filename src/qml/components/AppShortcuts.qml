import QtQuick

Item {
    id: shortcutsRoot
    visible: false

    property bool textInputFocused: false

    signal composeRequested()
    signal replyRequested()
    signal replyAllRequested()
    signal forwardRequested()
    signal focusSearchRequested()
    signal settingsRequested()
    signal cyclePaneFocusRequested()

    Shortcut {
        sequence: appSettings.shortcuts.cyclePaneFocus || ""
        enabled: sequence.length > 0
        onActivated: shortcutsRoot.cyclePaneFocusRequested()
    }

    Shortcut {
        sequences: [StandardKey.New]
        enabled: accountController.accountCount > 0
        onActivated: shortcutsRoot.composeRequested()
    }
    Shortcut {
        sequence: appSettings.shortcuts.compose || ""
        enabled: sequence.length > 0 && !shortcutsRoot.textInputFocused && accountController.accountCount > 0
        onActivated: shortcutsRoot.composeRequested()
    }
    Shortcut {
        sequence: appSettings.shortcuts.reply || ""
        enabled: sequence.length > 0 && !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: shortcutsRoot.replyRequested()
    }
    Shortcut {
        sequence: appSettings.shortcuts.replyAll || ""
        enabled: sequence.length > 0 && !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: shortcutsRoot.replyAllRequested()
    }
    Shortcut {
        sequence: appSettings.shortcuts.forward || ""
        enabled: sequence.length > 0 && !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: shortcutsRoot.forwardRequested()
    }
    Shortcut {
        sequence: appSettings.shortcuts.star || ""
        enabled: sequence.length > 0 && !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: {
            const nextStar = !messageController.starred
            messageController.toggleStar(messageController.messageId, nextStar)
            threadListModel.updateFlagsOptimistic(messageController.messageId, messageController.unread, nextStar)
        }
    }
    Shortcut {
        sequence: appSettings.shortcuts.toggleRead || ""
        enabled: sequence.length > 0 && !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: {
            const markRead = messageController.unread
            messageController.toggleRead(messageController.messageId, markRead)
            threadListModel.updateFlagsOptimistic(messageController.messageId, !markRead, messageController.starred)
        }
    }
    Shortcut {
        sequence: appSettings.shortcuts.archive || ""
        enabled: sequence.length > 0 && !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: {
            const id = messageController.messageId
            messageController.archiveMessage(id)
            threadListModel.removeMessageOptimistic(id)
        }
    }
    Shortcut {
        sequence: appSettings.shortcuts["delete"] || ""
        enabled: sequence.length > 0 && !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: {
            const id = messageController.messageId
            messageController.deleteMessage(id)
            threadListModel.removeMessageOptimistic(id)
        }
    }
    Shortcut {
        sequence: appSettings.shortcuts.focusSearch || ""
        enabled: sequence.length > 0 && !shortcutsRoot.textInputFocused
        onActivated: shortcutsRoot.focusSearchRequested()
    }
    Shortcut {
        sequence: appSettings.shortcuts.settings || ""
        enabled: sequence.length > 0
        onActivated: shortcutsRoot.settingsRequested()
    }
    Shortcut {
        sequence: appSettings.shortcuts.quit || ""
        enabled: sequence.length > 0
        onActivated: Qt.quit()
    }
}
