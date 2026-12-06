pragma Singleton
import QtQuick

QtObject {
    id: theme

    readonly property bool isDark: Qt.styleHints.colorScheme === Qt.ColorScheme.Dark

    readonly property int smallSpacing: 4
    readonly property int mediumSpacing: 6
    readonly property int largeSpacing: 8

    readonly property int iconSizeSmall: 16
    readonly property int iconSizeMedium: 22
    readonly property int iconSizeLarge: 32
    readonly property int iconSizeHuge: 64

    readonly property color textColor: isDark ? "#eff0f1" : "#1e1e1e"
    readonly property color disabledTextColor: isDark ? "#a1a9b1" : "#6e6e6e"
    readonly property color backgroundColor: isDark ? "#232629" : "#f4f4f5"
    readonly property color alternateBackgroundColor: isDark ? "#2a2e32" : "#f7f7f8"
    readonly property color baseColor: isDark ? "#1b1e20" : "#ffffff"
    readonly property color highlightColor: isDark ? "#2980b9" : "#2e7dd1"
    readonly property color highlightedTextColor: "#ffffff"
    readonly property color linkColor: isDark ? "#5dade2" : "#1a67c0"
    readonly property color buttonColor: isDark ? "#31363b" : "#e8e8ea"
    readonly property color buttonTextColor: isDark ? "#eff0f1" : "#1e1e1e"

    readonly property color positiveTextColor: "#27ae60"
    readonly property color neutralTextColor: "#f39c12"
    readonly property color negativeTextColor: "#da4453"

    readonly property color separatorColor: isDark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0, 0, 0, 0.12)
    readonly property color hoverColor: isDark ? Qt.rgba(0.16, 0.50, 0.73, 0.18) : Qt.rgba(0.18, 0.49, 0.82, 0.10)

    readonly property font defaultFont: Qt.application.font
    readonly property font smallFont: Qt.font({
        family: Qt.application.font.family,
        pointSize: Math.max(8, (Qt.application.font.pointSize > 0 ? Qt.application.font.pointSize : 10) - 1)
    })
}
