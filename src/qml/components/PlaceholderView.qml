import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import "../theme"

Item {
    id: root

    property string iconName: ""
    property string text: ""
    property string explanation: ""
    property string actionText: ""
    signal actionTriggered()

    implicitWidth: col.implicitWidth
    implicitHeight: col.implicitHeight

    ColumnLayout {
        id: col
        anchors.centerIn: parent
        width: parent.width
        spacing: Theme.largeSpacing

        Controls.Button {
            visible: root.iconName.length > 0
            Layout.alignment: Qt.AlignHCenter
            enabled: false
            flat: true
            icon.name: root.iconName
            icon.width: Theme.iconSizeHuge
            icon.height: Theme.iconSizeHuge
            background: Item {}
        }

        Controls.Label {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignHCenter
            horizontalAlignment: Text.AlignHCenter
            text: root.text
            wrapMode: Text.WordWrap
            font.pixelSize: Math.round(Theme.defaultFont.pixelSize > 0 ? Theme.defaultFont.pixelSize * 1.35 : 18)
            font.bold: true
            color: Theme.textColor
        }

        Controls.Label {
            visible: root.explanation.length > 0
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignHCenter
            horizontalAlignment: Text.AlignHCenter
            text: root.explanation
            wrapMode: Text.WordWrap
            color: Theme.disabledTextColor
        }

        Controls.Button {
            visible: root.actionText.length > 0
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Theme.smallSpacing
            text: root.actionText
            onClicked: root.actionTriggered()
        }
    }
}
