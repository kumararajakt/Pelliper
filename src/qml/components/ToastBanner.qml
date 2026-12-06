import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

Rectangle {
    id: root

    property string message: ""
    property string actionText: ""
    property var actionCallback: null

    function show(text, duration, actText, callback) {
        message = text || ""
        actionText = actText || ""
        actionCallback = callback || null

        if (typeof duration === "number") {
            hideTimer.interval = duration
        } else if (duration === "long") {
            hideTimer.interval = 6000
        } else {
            hideTimer.interval = 3500
        }

        visible = true
        hideTimer.restart()
    }

    function hide() {
        hideTimer.stop()
        visible = false
    }

    visible: false
    z: 999
    radius: 6
    color: "#e6232629"
    border.width: 1
    border.color: Qt.rgba(1, 1, 1, 0.18)
    implicitWidth: Math.min(parent ? parent.width - Theme.largeSpacing * 4 : 420, row.implicitWidth + Theme.largeSpacing * 3)
    implicitHeight: row.implicitHeight + Theme.largeSpacing * 2

    Timer {
        id: hideTimer
        repeat: false
        onTriggered: root.visible = false
    }

    RowLayout {
        id: row
        anchors.centerIn: parent
        width: parent.width - Theme.largeSpacing * 2
        spacing: Theme.largeSpacing

        Controls.Label {
            Layout.fillWidth: true
            text: root.message
            color: "#ffffff"
            wrapMode: Text.WordWrap
        }

        Controls.Button {
            visible: root.actionText.length > 0
            text: root.actionText
            onClicked: {
                const cb = root.actionCallback
                root.hide()
                if (cb) {
                    cb()
                }
            }
        }
    }
}
