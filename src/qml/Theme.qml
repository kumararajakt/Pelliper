pragma Singleton
import QtQuick

QtObject {
    id: theme

    readonly property int smallSpacing: 4
    readonly property int mediumSpacing: 6
    readonly property int largeSpacing: 8

    readonly property int iconSizeSmall: 16
    readonly property int iconSizeMedium: 22
    readonly property int iconSizeLarge: 32
    readonly property int iconSizeHuge: 64

    readonly property color textColor: "#1e1e1e"
    readonly property color disabledTextColor: "#6e6e6e"
    readonly property color backgroundColor: "#f4f4f5"
    readonly property color alternateBackgroundColor: "#f7f7f8"
    readonly property color baseColor: "#ffffff"
    readonly property color highlightColor: "#2e7dd1"
    readonly property color highlightedTextColor: "#ffffff"
    readonly property color linkColor: "#1a67c0"
    readonly property color buttonColor: "#e8e8ea"
    readonly property color buttonTextColor: "#1e1e1e"

    readonly property color positiveTextColor: "#27ae60"
    readonly property color neutralTextColor: "#f39c12"
    readonly property color negativeTextColor: "#da4453"

    readonly property color separatorColor: Qt.rgba(0, 0, 0, 0.12)
    readonly property color hoverColor: Qt.rgba(0.18, 0.49, 0.82, 0.10)

    readonly property font defaultFont: Qt.application.font
    readonly property font smallFont: Qt.font({
        family: Qt.application.font.family,
        pointSize: Math.max(8, (Qt.application.font.pointSize > 0 ? Qt.application.font.pointSize : 10) - 1)
    })
}
