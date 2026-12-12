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
        sequence: "F6"
        onActivated: shortcutsRoot.cyclePaneFocusRequested()
    }

    Shortcut {
        sequences: [StandardKey.New]
        enabled: accountController.accountCount > 0
        onActivated: shortcutsRoot.composeRequested()
    }
    Shortcut {
        sequence: "c"
        enabled: !shortcutsRoot.textInputFocused && accountController.accountCount > 0
        onActivated: shortcutsRoot.composeRequested()
    }
    Shortcut {
        sequence: "r"
        enabled: !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: shortcutsRoot.replyRequested()
    }
    Shortcut {
        sequence: "a"
        enabled: !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: shortcutsRoot.replyAllRequested()
    }
    Shortcut {
        sequence: "f"
        enabled: !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: shortcutsRoot.forwardRequested()
    }
    Shortcut {
        sequence: "s"
        enabled: !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: {
            const nextStar = !messageController.starred
            messageController.toggleStar(messageController.messageId, nextStar)
            threadListModel.updateFlagsOptimistic(messageController.messageId, messageController.unread, nextStar)
        }
    }
    Shortcut {
        sequence: "u"
        enabled: !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: {
            const markRead = messageController.unread
            messageController.toggleRead(messageController.messageId, markRead)
            threadListModel.updateFlagsOptimistic(messageController.messageId, !markRead, messageController.starred)
        }
    }
    Shortcut {
        sequence: "e"
        enabled: !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: {
            const id = messageController.messageId
            messageController.archiveMessage(id)
            threadListModel.removeMessageOptimistic(id)
        }
    }
    Shortcut {
        sequences: ["Delete", "#"]
        enabled: !shortcutsRoot.textInputFocused && messageController.messageId > 0
        onActivated: {
            const id = messageController.messageId
            messageController.deleteMessage(id)
            threadListModel.removeMessageOptimistic(id)
        }
    }
    Shortcut {
        sequence: "/"
        enabled: !shortcutsRoot.textInputFocused
        onActivated: shortcutsRoot.focusSearchRequested()
    }
    Shortcut {
        sequences: [StandardKey.Preferences]
        onActivated: shortcutsRoot.settingsRequested()
    }
    Shortcut {
        sequences: [StandardKey.Quit]
        onActivated: Qt.quit()
    }
}
