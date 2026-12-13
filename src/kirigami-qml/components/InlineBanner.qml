import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import com.pelliper.app

Rectangle {
    id: root

    enum Type {
        Information,
        Positive,
        Warning,
        Error
    }

    property int type: InlineBanner.Type.Information
    property string text: ""
    property bool showCloseButton: false

    readonly property color accentColor: {
        switch (type) {
        case InlineBanner.Type.Positive:
            return Theme.positiveTextColor
        case InlineBanner.Type.Warning:
            return Theme.neutralTextColor
        case InlineBanner.Type.Error:
            return Theme.negativeTextColor
        default:
            return Theme.highlightColor
        }
    }

    implicitHeight: contentRow.implicitHeight + Theme.largeSpacing * 2
    radius: 4
    color: Qt.rgba(accentColor.r, accentColor.g, accentColor.b, 0.12)
    border.width: 1
    border.color: Qt.rgba(accentColor.r, accentColor.g, accentColor.b, 0.55)

    RowLayout {
        id: contentRow
        anchors {
            left: parent.left
            right: parent.right
            verticalCenter: parent.verticalCenter
            margins: Theme.largeSpacing
        }
        spacing: Theme.largeSpacing

        Rectangle {
            Layout.preferredWidth: 18
            Layout.preferredHeight: 18
            Layout.alignment: Qt.AlignTop
            radius: 9
            color: root.accentColor

            Controls.Label {
                anchors.centerIn: parent
                text: root.type === InlineBanner.Type.Error ? "!" : (root.type === InlineBanner.Type.Warning ? "!" : "i")
                color: "#ffffff"
                font.bold: true
                font.pixelSize: 11
            }
        }

        Controls.Label {
            Layout.fillWidth: true
            text: root.text
            wrapMode: Text.WordWrap
            color: Theme.textColor
        }

        Controls.ToolButton {
            visible: root.showCloseButton
            text: "×"
            onClicked: root.visible = false
        }
    }
}
