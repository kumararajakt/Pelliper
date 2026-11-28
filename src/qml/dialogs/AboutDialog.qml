import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Kirigami.Dialog {
    title: i18n("About Pelliper")
    standardButtons: Kirigami.Dialog.Close
    padding: Kirigami.Units.largeSpacing

    ColumnLayout {
        spacing: Kirigami.Units.smallSpacing
        Kirigami.Heading {
            text: i18n("Pelliper 0.1.0")
            level: 2
        }
        Controls.Label {
            text: i18n("Qt/Kirigami email client")
            wrapMode: Text.WordWrap
        }
        Controls.Label {
            text: i18n("Daemon status: %1", daemonClient.statusText)
            opacity: 0.75
        }
    }
}
