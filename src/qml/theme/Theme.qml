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

    readonly property SystemPalette palette: SystemPalette {
        colorGroup: SystemPalette.Active
    }

    readonly property SystemPalette disabledPalette: SystemPalette {
        colorGroup: SystemPalette.Disabled
    }

    readonly property color textColor: palette.windowText
    readonly property color disabledTextColor: disabledPalette.windowText
    readonly property color backgroundColor: palette.window
    readonly property color alternateBackgroundColor: palette.alternateBase
    readonly property color baseColor: palette.base
    readonly property color highlightColor: palette.highlight
    readonly property color highlightedTextColor: palette.highlightedText
    readonly property color linkColor: palette.link
    readonly property color buttonColor: palette.button
    readonly property color buttonTextColor: palette.buttonText

    readonly property color positiveTextColor: "#27ae60"
    readonly property color neutralTextColor: "#f39c12"
    readonly property color negativeTextColor: "#da4453"

    readonly property color separatorColor: Qt.rgba(textColor.r, textColor.g, textColor.b, 0.14)
    readonly property color hoverColor: Qt.rgba(highlightColor.r, highlightColor.g, highlightColor.b, 0.12)

    readonly property FontMetrics _fontMetrics: FontMetrics {}
    readonly property font defaultFont: _fontMetrics.font
    readonly property font smallFont: Qt.font({
        family: _fontMetrics.font.family,
        pointSize: Math.max(8, _fontMetrics.font.pointSize - 1)
    })
}
