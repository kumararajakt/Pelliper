pragma Singleton
import QtQuick

QtObject {
    id: theme

    readonly property SystemPalette activePalette: SystemPalette {
        colorGroup: SystemPalette.Active
    }
    readonly property SystemPalette disabledPalette: SystemPalette {
        colorGroup: SystemPalette.Disabled
    }

    readonly property bool isDark: Qt.styleHints.colorScheme === Qt.ColorScheme.Dark
                                   || activePalette.window.hslLightness < 0.5

    readonly property int smallSpacing: 4
    readonly property int mediumSpacing: 6
    readonly property int largeSpacing: 8

    readonly property int iconSizeSmall: 16
    readonly property int iconSizeMedium: 22
    readonly property int iconSizeLarge: 32
    readonly property int iconSizeHuge: 64

    readonly property color textColor: activePalette.windowText
    readonly property color disabledTextColor: disabledPalette.windowText
    readonly property color backgroundColor: activePalette.window
    readonly property color alternateBackgroundColor: activePalette.alternateBase
    readonly property color baseColor: activePalette.base
    readonly property color highlightColor: activePalette.highlight
    readonly property color highlightedTextColor: activePalette.highlightedText
    readonly property color linkColor: isDark
                                       ? Qt.lighter(activePalette.highlight, 1.35)
                                       : Qt.darker(activePalette.highlight, 1.15)
    readonly property color buttonColor: activePalette.button
    readonly property color buttonTextColor: activePalette.buttonText

    readonly property color positiveTextColor: isDark ? "#2ecc71" : "#1e8449"
    readonly property color neutralTextColor: isDark ? "#f5b041" : "#b9770e"
    readonly property color negativeTextColor: isDark ? "#f16a6a" : "#c0392b"

    readonly property color separatorColor: Qt.alpha(activePalette.windowText, 0.14)
    readonly property color hoverColor: Qt.alpha(activePalette.highlight, isDark ? 0.18 : 0.12)

    readonly property font defaultFont: Qt.application.font
    readonly property font smallFont: Qt.font({
        family: Qt.application.font.family,
        pointSize: Math.max(8, (Qt.application.font.pointSize > 0 ? Qt.application.font.pointSize : 10) - 1)
    })
}
