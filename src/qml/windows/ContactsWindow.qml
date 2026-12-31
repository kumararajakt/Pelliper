import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import Qt.labs.platform as Platform
import com.pelliper.contacts

Window {
    id: contactsWindow
    width: 980
    height: 640
    minimumWidth: 760
    minimumHeight: 500
    visible: true
    title: qsTr("Contacts")
    color: Theme.backgroundColor

    Platform.MenuBar {
        Platform.Menu {
            title: qsTr("&File")
            Platform.MenuItem {
                text: qsTr("&New Contact…")
                shortcut: StandardKey.New
                onTriggered: openEditContact(null)
            }
            Platform.MenuItem {
                text: qsTr("New &Address Book…")
                onTriggered: addBookDialog.open()
            }
            Platform.MenuItem {
                text: qsTr("&Import vCard (.vcf)…")
                onTriggered: {
                    vcfTextArea.text = "";
                    importVcfDialog.open();
                }
            }
            Platform.MenuSeparator {}
            Platform.MenuItem {
                text: qsTr("&Sync All Address Books")
                shortcut: StandardKey.Refresh
                onTriggered: contactsController.syncAllBooks()
            }
            Platform.MenuSeparator {}
            Platform.MenuItem {
                text: qsTr("&Quit")
                role: Platform.MenuItem.QuitRole
                shortcut: StandardKey.Quit
                onTriggered: Qt.quit()
            }
        }

        Platform.Menu {
            title: qsTr("&View")
            Platform.MenuItem {
                text: qsTr("&All Contacts")
                onTriggered: {
                    selectedBookId = 0;
                    contactsController.loadContacts(0, searchField.text);
                }
            }
            Platform.MenuItem {
                text: qsTr("&Search Contacts")
                shortcut: StandardKey.Find
                onTriggered: searchField.forceActiveFocus()
            }
        }

        Platform.Menu {
            title: qsTr("&Help")
            Platform.MenuItem {
                text: qsTr("&About Contacts")
                role: Platform.MenuItem.AboutRole
                onTriggered: aboutContactsDialog.open()
            }
        }
    }

    property int selectedBookId: 0 // 0 = All Contacts
    property var selectedContact: null
    property string statusBanner: ""

    readonly property color borderCol: Theme.isDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(0, 0, 0, 0.10)
    readonly property color cardBg: Theme.isDark ? Qt.rgba(1, 1, 1, 0.05) : Qt.rgba(0, 0, 0, 0.03)
    readonly property color hoverBg: Theme.isDark ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(0, 0, 0, 0.06)

    function initialsFor(name, email) {
        var src = (name && name.trim().length > 0) ? name.trim() : (email || "?");
        var parts = src.split(/\s+/);
        if (parts.length >= 2) {
            return (parts[0].charAt(0) + parts[1].charAt(0)).toUpperCase();
        }
        return src.substring(0, 2).toUpperCase();
    }

    function bookNameForId(bookId) {
        var books = contactsController.addressBooks || [];
        for (var i = 0; i < books.length; ++i) {
            if (books[i].id === bookId) return books[i].name;
        }
        return qsTr("Personal");
    }

    function openEditContact(contact) {
        contactDialog.editingUid = contact ? (contact.uid || "") : "";
        contactDialog.editingBookId = contact ? (contact.address_book_id || 0) : (selectedBookId > 0 ? selectedBookId : 0);
        contactNameField.text = contact ? (contact.display_name || "") : "";
        contactEmailField.text = contact ? (contact.email || "") : "";
        contactPhoneField.text = contact ? (contact.phone || "") : "";
        contactOrgField.text = contact ? (contact.organization || "") : "";
        contactNotesField.text = contact ? (contact.notes || "") : "";
        contactDialog.open();
    }

    Component.onCompleted: {
        contactsController.refreshBooks();
        contactsController.loadContacts(0, "");
    }

    Connections {
        target: contactsController
        function onContactsChanged() {
            var list = contactsController.contacts || [];
            if (selectedContact) {
                var found = null;
                for (var i = 0; i < list.length; ++i) {
                    if (list[i].id === selectedContact.id) {
                        found = list[i];
                        break;
                    }
                }
                selectedContact = found;
            }
            if (!selectedContact && list.length > 0) {
                selectedContact = list[0];
            }
        }
        function onContactsError(err) {
            statusBanner = err;
            errorTimer.restart();
        }
        function onGoogleContactsConnected(synced) {
            addBookDialog.close();
            statusBanner = qsTr("Synced %1 Google contacts").arg(synced);
            errorTimer.restart();
        }
    }

    Timer {
        id: errorTimer
        interval: 5000
        onTriggered: statusBanner = ""
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Status banner if error/info
        Rectangle {
            Layout.fillWidth: true
            height: statusBanner.length > 0 ? 34 : 0
            visible: statusBanner.length > 0
            color: Theme.isDark ? "#1e3a5f" : "#dbeafe"
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                Label {
                    Layout.fillWidth: true
                    text: statusBanner
                    color: Theme.textColor
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
                ToolButton {
                    text: "✕"
                    onClicked: statusBanner = ""
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // 1. Left Sidebar: Address Books
            Rectangle {
                Layout.preferredWidth: 230
                Layout.fillHeight: true
                color: Theme.alternateBackgroundColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Address Books")
                            font.pixelSize: 13
                            font.bold: true
                            color: Theme.disabledTextColor
                        }
                        ToolButton {
                            text: "↻"
                            enabled: !contactsController.syncing
                            ToolTip { y: parent.height + 6; delay: 450; visible: parent.hovered && !parent.down; text: qsTr("Sync all address books") }
                            onClicked: contactsController.syncAllBooks()
                            contentItem: Label {
                                text: parent.text
                                color: Theme.textColor
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                        ToolButton {
                            text: "+"
                            ToolTip { y: parent.height + 6; delay: 450; visible: parent.hovered && !parent.down; text: qsTr("Add address book") }
                            onClicked: addBookDialog.open()
                            contentItem: Label {
                                text: parent.text
                                font.pixelSize: 16
                                color: Theme.textColor
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }

                    // All Contacts pill
                    Rectangle {
                        Layout.fillWidth: true
                        height: 36
                        radius: 8
                        color: selectedBookId === 0 ? Theme.highlightColor : (allArea.containsMouse ? hoverBg : "transparent")
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("All Contacts")
                                font.pixelSize: 13
                                font.bold: selectedBookId === 0
                                color: selectedBookId === 0 ? Theme.highlightedTextColor : Theme.textColor
                            }
                        }
                        MouseArea {
                            id: allArea
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                selectedBookId = 0;
                                contactsController.loadContacts(0, searchField.text);
                            }
                        }
                    }

                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 4
                        model: contactsController.addressBooks

                        delegate: Rectangle {
                            width: ListView.view.width
                            height: 36
                            radius: 8
                            readonly property bool isSel: selectedBookId === modelData.id
                            color: isSel ? Theme.highlightColor : (bookMouse.containsMouse ? hoverBg : "transparent")

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 6
                                spacing: 4

                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.name || qsTr("Contacts")
                                    font.pixelSize: 13
                                    font.bold: isSel
                                    color: isSel ? Theme.highlightedTextColor : Theme.textColor
                                    elide: Text.ElideRight
                                }

                                ToolButton {
                                    visible: !modelData.is_local
                                    implicitWidth: 24
                                    implicitHeight: 24
                                    text: "↻"
                                    ToolTip { y: parent.height + 6; delay: 450; visible: parent.hovered && !parent.down; text: qsTr("Sync") }
                                    onClicked: contactsController.syncBook(modelData.id)
                                    contentItem: Label {
                                        text: parent.text
                                        font.pixelSize: 12
                                        color: isSel ? Theme.highlightedTextColor : Theme.disabledTextColor
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                }

                                ToolButton {
                                    visible: !modelData.is_local || modelData.id > 1
                                    implicitWidth: 24
                                    implicitHeight: 24
                                    text: "✕"
                                    ToolTip { y: parent.height + 6; delay: 450; visible: parent.hovered && !parent.down; text: qsTr("Remove address book") }
                                    onClicked: contactsController.deleteBook(modelData.id)
                                    contentItem: Label {
                                        text: parent.text
                                        font.pixelSize: 11
                                        color: isSel ? Theme.highlightedTextColor : Theme.disabledTextColor
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                }
                            }

                            MouseArea {
                                id: bookMouse
                                anchors.fill: parent
                                anchors.rightMargin: (!modelData.is_local ? 52 : (modelData.id > 1 ? 28 : 0))
                                hoverEnabled: true
                                onClicked: {
                                    selectedBookId = modelData.id;
                                    contactsController.loadContacts(selectedBookId, searchField.text);
                                }
                            }
                        }
                    }

                    Button {
                        Layout.fillWidth: true
                        text: qsTr("Import vCard (.vcf)")
                        onClicked: {
                            vcfTextArea.text = "";
                            importVcfDialog.open();
                        }
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                color: borderCol
            }

            // 2. Middle Pane: Contact List
            Rectangle {
                Layout.preferredWidth: 300
                Layout.fillHeight: true
                color: Theme.backgroundColor

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    // Search & + Contact header
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 10
                        spacing: 8

                        TextField {
                            id: searchField
                            Layout.fillWidth: true
                            placeholderText: qsTr("Search contacts…")
                            color: Theme.textColor
                            placeholderTextColor: Theme.disabledTextColor
                            background: Rectangle {
                                radius: 8
                                color: Theme.baseColor
                                border.color: borderCol
                                border.width: 1
                            }
                            onTextChanged: contactsController.loadContacts(selectedBookId, text)
                        }

                        Button {
                            text: qsTr("+ New")
                            onClicked: openEditContact(null)
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: borderCol
                    }

                    ListView {
                        id: contactsListView
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: contactsController.contacts

                        delegate: Rectangle {
                            width: contactsListView.width
                            height: 58
                            readonly property bool isSel: selectedContact && selectedContact.id === modelData.id
                            color: isSel ? Theme.highlightColor : (cMouse.containsMouse ? hoverBg : "transparent")

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                spacing: 10

                                Rectangle {
                                    width: 36
                                    height: 36
                                    radius: 18
                                    color: isSel ? Qt.rgba(1, 1, 1, 0.25) : Theme.highlightColor
                                    Label {
                                        anchors.centerIn: parent
                                        text: initialsFor(modelData.display_name, modelData.email)
                                        color: Theme.highlightedTextColor
                                        font.pixelSize: 13
                                        font.bold: true
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Label {
                                        Layout.fillWidth: true
                                        text: (modelData.display_name && modelData.display_name.length > 0)
                                              ? modelData.display_name
                                              : (modelData.email || qsTr("(No Name)"))
                                        font.pixelSize: 13
                                        font.bold: true
                                        color: isSel ? Theme.highlightedTextColor : Theme.textColor
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.email || modelData.phone || modelData.organization || ""
                                        font.pixelSize: 11
                                        color: isSel ? Qt.rgba(1, 1, 1, 0.85) : Theme.disabledTextColor
                                        elide: Text.ElideRight
                                        visible: text.length > 0
                                    }
                                }
                            }

                            Rectangle {
                                anchors.bottom: parent.bottom
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.leftMargin: 58
                                height: 1
                                color: borderCol
                            }

                            MouseArea {
                                id: cMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: selectedContact = modelData
                            }
                        }

                        Label {
                            anchors.centerIn: parent
                            visible: contactsListView.count === 0
                            text: contactsController.syncing ? qsTr("Syncing contacts…") : qsTr("No contacts found")
                            color: Theme.disabledTextColor
                            font.pixelSize: 13
                        }
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                color: borderCol
            }

            // 3. Right Pane: Contact Detail
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Theme.backgroundColor

                Label {
                    anchors.centerIn: parent
                    visible: !selectedContact
                    text: qsTr("Select a contact to view details")
                    color: Theme.disabledTextColor
                    font.pixelSize: 14
                }

                ScrollView {
                    anchors.fill: parent
                    visible: selectedContact !== null
                    contentWidth: availableWidth

                    ColumnLayout {
                        width: parent.width
                        anchors.margins: 28
                        spacing: 18

                        Item { height: 8 }

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 28
                            Layout.rightMargin: 28
                            spacing: 18

                            Rectangle {
                                width: 68
                                height: 68
                                radius: 34
                                color: Theme.highlightColor
                                Label {
                                    anchors.centerIn: parent
                                    text: selectedContact ? initialsFor(selectedContact.display_name, selectedContact.email) : ""
                                    color: Theme.highlightedTextColor
                                    font.pixelSize: 24
                                    font.bold: true
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label {
                                    Layout.fillWidth: true
                                    text: selectedContact
                                          ? ((selectedContact.display_name && selectedContact.display_name.length > 0)
                                             ? selectedContact.display_name : (selectedContact.email || qsTr("(No Name)")))
                                          : ""
                                    font.pixelSize: 22
                                    font.bold: true
                                    color: Theme.textColor
                                    wrapMode: Text.WordWrap
                                }
                                Label {
                                    visible: text.length > 0
                                    text: selectedContact ? (selectedContact.organization || "") : ""
                                    font.pixelSize: 13
                                    color: Theme.disabledTextColor
                                }
                                Label {
                                    text: selectedContact ? bookNameForId(selectedContact.address_book_id) : ""
                                    font.pixelSize: 11
                                    color: Theme.disabledTextColor
                                }
                            }

                            RowLayout {
                                spacing: 8
                                Button {
                                    text: qsTr("Edit")
                                    onClicked: openEditContact(selectedContact)
                                }
                                Button {
                                    text: qsTr("Delete")
                                    onClicked: {
                                        if (selectedContact) {
                                            var id = selectedContact.id;
                                            selectedContact = null;
                                            contactsController.deleteContact(id);
                                        }
                                    }
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.leftMargin: 28
                            Layout.rightMargin: 28
                            height: 1
                            color: borderCol
                        }

                        // Detail fields card
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.leftMargin: 28
                            Layout.rightMargin: 28
                            implicitHeight: detailCol.implicitHeight + 28
                            radius: 10
                            color: cardBg
                            border.color: borderCol
                            border.width: 1

                            ColumnLayout {
                                id: detailCol
                                anchors.fill: parent
                                anchors.margins: 14
                                spacing: 12

                                ColumnLayout {
                                    visible: selectedContact && selectedContact.email && selectedContact.email.length > 0
                                    spacing: 2
                                    Label { text: qsTr("Email"); font.pixelSize: 11; color: Theme.disabledTextColor }
                                    TextEdit {
                                        text: selectedContact ? (selectedContact.email || "") : ""
                                        readOnly: true
                                        selectByMouse: true
                                        color: Theme.linkColor
                                        font.pixelSize: 14
                                    }
                                }

                                ColumnLayout {
                                    visible: selectedContact && selectedContact.phone && selectedContact.phone.length > 0
                                    spacing: 2
                                    Label { text: qsTr("Phone"); font.pixelSize: 11; color: Theme.disabledTextColor }
                                    TextEdit {
                                        text: selectedContact ? (selectedContact.phone || "") : ""
                                        readOnly: true
                                        selectByMouse: true
                                        color: Theme.textColor
                                        font.pixelSize: 14
                                    }
                                }

                                ColumnLayout {
                                    visible: selectedContact && selectedContact.organization && selectedContact.organization.length > 0
                                    spacing: 2
                                    Label { text: qsTr("Organization"); font.pixelSize: 11; color: Theme.disabledTextColor }
                                    TextEdit {
                                        text: selectedContact ? (selectedContact.organization || "") : ""
                                        readOnly: true
                                        selectByMouse: true
                                        color: Theme.textColor
                                        font.pixelSize: 14
                                    }
                                }

                                ColumnLayout {
                                    visible: selectedContact && selectedContact.notes && selectedContact.notes.length > 0
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Label { text: qsTr("Notes"); font.pixelSize: 11; color: Theme.disabledTextColor }
                                    TextEdit {
                                        Layout.fillWidth: true
                                        text: selectedContact ? (selectedContact.notes || "") : ""
                                        readOnly: true
                                        selectByMouse: true
                                        wrapMode: TextEdit.WordWrap
                                        color: Theme.textColor
                                        font.pixelSize: 13
                                    }
                                }

                                Label {
                                    visible: selectedContact
                                             && !(selectedContact.email && selectedContact.email.length > 0)
                                             && !(selectedContact.phone && selectedContact.phone.length > 0)
                                             && !(selectedContact.organization && selectedContact.organization.length > 0)
                                             && !(selectedContact.notes && selectedContact.notes.length > 0)
                                    text: qsTr("No additional details")
                                    color: Theme.disabledTextColor
                                    font.pixelSize: 13
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Add Address Book Popup
    Popup {
        id: addBookDialog
        modal: true
        anchors.centerIn: Overlay.overlay
        width: 420
        padding: 20

        background: Rectangle {
            radius: 12
            color: Theme.alternateBackgroundColor
            border.color: borderCol
            border.width: 1
        }

        ColumnLayout {
            width: parent.width
            spacing: 12

            Label {
                text: qsTr("Add Address Book")
                font.pixelSize: 16
                font.bold: true
                color: Theme.textColor
            }

            ComboBox {
                id: providerCombo
                Layout.fillWidth: true
                model: [
                    "Local Address Book",
                    "Google Contacts (OAuth2)",
                    "Fastmail (CardDAV)",
                    "iCloud (CardDAV)",
                    "Nextcloud (CardDAV)",
                    "Custom CardDAV"
                ]
                onCurrentIndexChanged: {
                    if (currentIndex === 2) {
                        bookNameField.text = "Fastmail";
                        bookUrlField.text = "https://carddav.fastmail.com/";
                    } else if (currentIndex === 3) {
                        bookNameField.text = "iCloud";
                        bookUrlField.text = "https://contacts.icloud.com/";
                    } else if (currentIndex === 4) {
                        bookNameField.text = "Nextcloud";
                        bookUrlField.text = "https://cloud.example.com/remote.php/dav/addressbooks/users/USER/contacts/";
                    } else if (currentIndex === 5) {
                        bookNameField.text = "";
                        bookUrlField.text = "";
                    }
                }
            }

            TextField {
                id: googleEmailField
                visible: providerCombo.currentIndex === 1
                Layout.fillWidth: true
                placeholderText: qsTr("Google email (e.g. user@gmail.com)")
                color: Theme.textColor
            }

            TextField {
                id: bookNameField
                visible: providerCombo.currentIndex !== 1
                Layout.fillWidth: true
                placeholderText: qsTr("Address book name")
                color: Theme.textColor
            }

            TextField {
                id: bookUrlField
                visible: providerCombo.currentIndex >= 2
                Layout.fillWidth: true
                placeholderText: qsTr("CardDAV URL")
                color: Theme.textColor
            }

            TextField {
                id: bookUserField
                visible: providerCombo.currentIndex >= 2
                Layout.fillWidth: true
                placeholderText: qsTr("Username / Email")
                color: Theme.textColor
            }

            TextField {
                id: bookPassField
                visible: providerCombo.currentIndex >= 2
                Layout.fillWidth: true
                echoMode: TextInput.Password
                placeholderText: qsTr("Password / App Password")
                color: Theme.textColor
            }

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button {
                    text: qsTr("Cancel")
                    onClicked: addBookDialog.close()
                }
                Button {
                    text: providerCombo.currentIndex === 1 ? qsTr("Sign in with Google") : qsTr("Add")
                    onClicked: {
                        if (providerCombo.currentIndex === 1) {
                            contactsController.startGoogleOAuth(googleEmailField.text);
                        } else if (providerCombo.currentIndex === 0) {
                            contactsController.createBook(
                                bookNameField.text.length > 0 ? bookNameField.text : qsTr("Local Contacts"),
                                "", "", "");
                            addBookDialog.close();
                        } else {
                            contactsController.createBook(
                                bookNameField.text.length > 0 ? bookNameField.text : qsTr("CardDAV"),
                                bookUrlField.text,
                                bookUserField.text,
                                bookPassField.text);
                            addBookDialog.close();
                        }
                    }
                }
            }
        }
    }

    // New / Edit Contact Popup
    Popup {
        id: contactDialog
        modal: true
        anchors.centerIn: Overlay.overlay
        width: 420
        padding: 20

        property string editingUid: ""
        property int editingBookId: 0

        background: Rectangle {
            radius: 12
            color: Theme.alternateBackgroundColor
            border.color: borderCol
            border.width: 1
        }

        ColumnLayout {
            width: parent.width
            spacing: 10

            Label {
                text: contactDialog.editingUid.length > 0 ? qsTr("Edit Contact") : qsTr("New Contact")
                font.pixelSize: 16
                font.bold: true
                color: Theme.textColor
            }

            TextField {
                id: contactNameField
                Layout.fillWidth: true
                placeholderText: qsTr("Full name")
                color: Theme.textColor
            }
            TextField {
                id: contactEmailField
                Layout.fillWidth: true
                placeholderText: qsTr("Email address")
                color: Theme.textColor
            }
            TextField {
                id: contactPhoneField
                Layout.fillWidth: true
                placeholderText: qsTr("Phone number")
                color: Theme.textColor
            }
            TextField {
                id: contactOrgField
                Layout.fillWidth: true
                placeholderText: qsTr("Organization")
                color: Theme.textColor
            }
            TextArea {
                id: contactNotesField
                Layout.fillWidth: true
                Layout.preferredHeight: 90
                placeholderText: qsTr("Notes")
                color: Theme.textColor
                wrapMode: TextArea.Wrap
                background: Rectangle {
                    radius: 6
                    color: Theme.baseColor
                    border.color: borderCol
                    border.width: 1
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button {
                    text: qsTr("Cancel")
                    onClicked: contactDialog.close()
                }
                Button {
                    text: qsTr("Save")
                    onClicked: {
                        contactsController.upsertContact(
                            contactDialog.editingBookId,
                            contactDialog.editingUid,
                            contactNameField.text,
                            contactEmailField.text,
                            contactPhoneField.text,
                            contactOrgField.text,
                            contactNotesField.text
                        );
                        contactDialog.close();
                    }
                }
            }
        }
    }

    // Import VCF Popup
    Popup {
        id: importVcfDialog
        modal: true
        anchors.centerIn: Overlay.overlay
        width: 460
        padding: 20

        background: Rectangle {
            radius: 12
            color: Theme.alternateBackgroundColor
            border.color: borderCol
            border.width: 1
        }

        ColumnLayout {
            width: parent.width
            spacing: 10

            Label {
                text: qsTr("Import vCard (.vcf)")
                font.pixelSize: 16
                font.bold: true
                color: Theme.textColor
            }

            TextArea {
                id: vcfTextArea
                Layout.fillWidth: true
                Layout.preferredHeight: 180
                placeholderText: qsTr("Paste BEGIN:VCARD ... END:VCARD contents here")
                color: Theme.textColor
                wrapMode: TextArea.Wrap
                background: Rectangle {
                    radius: 6
                    color: Theme.baseColor
                    border.color: borderCol
                    border.width: 1
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button {
                    text: qsTr("Cancel")
                    onClicked: importVcfDialog.close()
                }
                Button {
                    text: qsTr("Import")
                    enabled: vcfTextArea.text.trim().length > 0
                    onClicked: {
                        contactsController.importVcf(selectedBookId, vcfTextArea.text);
                        importVcfDialog.close();
                    }
                }
            }
        }
    }

    Dialog {
        id: aboutContactsDialog
        modal: true
        anchors.centerIn: Overlay.overlay
        width: 310
        height: 330
        padding: 0
        header: null
        footer: null
        standardButtons: Dialog.NoButton

        background: Rectangle {
            radius: 14
            color: Theme.baseColor
            border.width: 1
            border.color: borderCol
        }

        contentItem: Item {
            anchors.fill: parent

            ToolButton {
                id: aboutCloseBtn
                anchors {
                    top: parent.top
                    left: parent.left
                    topMargin: 12
                    leftMargin: 12
                }
                width: 24
                height: 24
                padding: 0
                onClicked: aboutContactsDialog.close()

                background: Rectangle {
                    radius: 12
                    color: aboutCloseBtn.hovered
                        ? (Theme.isDark ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(0, 0, 0, 0.14))
                        : (Theme.isDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(0, 0, 0, 0.08))
                    border.width: 1
                    border.color: borderCol
                }

                contentItem: Label {
                    text: "×"
                    color: Theme.textColor
                    font.pixelSize: 15
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width - 48
                spacing: 12

                Image {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 92
                    Layout.preferredHeight: 92
                    sourceSize.width: 184
                    sourceSize.height: 184
                    source: "qrc:/icons/pelliper-contacts.svg"
                    fillMode: Image.PreserveAspectFit
                }

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    text: qsTr("Contacts")
                    color: Theme.textColor
                    font.bold: true
                    font.pixelSize: 22
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("Independent Qt contacts app backed by pelliper-daemon.")
                    color: Theme.disabledTextColor
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    font.pixelSize: 13
                }

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 6
                    text: "https://github.com/kumararajakt/Pelliper"
                    color: Theme.linkColor
                    font.underline: true
                    font.pixelSize: 14

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Qt.openUrlExternally("https://github.com/kumararajakt/Pelliper")
                    }
                }
            }
        }
    }
}
