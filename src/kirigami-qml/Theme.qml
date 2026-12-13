pragma Singleton
import QtQuick
import org.kde.kirigami as Kirigami

QtObject {
    id: theme

    readonly property bool isDark: Qt.styleHints.colorScheme === Qt.ColorScheme.Dark

    readonly property int smallSpacing: Kirigami.Units.smallSpacing
    readonly property int mediumSpacing: Kirigami.Units.mediumSpacing
    readonly property int largeSpacing: Kirigami.Units.largeSpacing

    readonly property int iconSizeSmall: Kirigami.Units.iconSizes.small
    readonly property int iconSizeMedium: Kirigami.Units.iconSizes.medium
    readonly property int iconSizeLarge: Kirigami.Units.iconSizes.large
    readonly property int iconSizeHuge: Kirigami.Units.iconSizes.huge

    readonly property color textColor: Kirigami.Theme.textColor
    readonly property color disabledTextColor: Kirigami.Theme.disabledTextColor
    readonly property color backgroundColor: Kirigami.Theme.backgroundColor
    readonly property color alternateBackgroundColor: Kirigami.Theme.alternateBackgroundColor
    readonly property color baseColor: Kirigami.Theme.backgroundColor
    readonly property color highlightColor: Kirigami.Theme.highlightColor
    readonly property color highlightedTextColor: Kirigami.Theme.highlightedTextColor
    readonly property color linkColor: Kirigami.Theme.linkColor
    readonly property color buttonColor: Kirigami.Theme.alternateBackgroundColor
    readonly property color buttonTextColor: Kirigami.Theme.textColor

    readonly property color positiveTextColor: Kirigami.Theme.positiveTextColor
    readonly property color neutralTextColor: Kirigami.Theme.neutralTextColor
    readonly property color negativeTextColor: Kirigami.Theme.negativeTextColor

    readonly property color separatorColor: isDark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0, 0, 0, 0.12)
    readonly property color hoverColor: Kirigami.Theme.hoverColor

    readonly property font defaultFont: Kirigami.Theme.defaultFont
    readonly property font smallFont: Kirigami.Theme.smallFont
}
