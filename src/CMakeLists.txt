add_executable(pelliper)

if(PELLIPER_USE_KDE)
    ecm_add_qml_module(pelliper
        URI "com.pelliper.app"
        GENERATE_PLUGIN_SOURCE
    )
endif()

target_sources(pelliper PRIVATE
    main.cpp
    app/AppSettings.h
    app/AppSettings.cpp
    app/AvatarImageProvider.h
    app/AvatarImageProvider.cpp
    app/AccountController.h
    app/AccountController.cpp
    app/CalendarController.h
    app/CalendarController.cpp
    app/MessageController.h
    app/MessageController.cpp
    app/NotificationService.h
    app/NotificationService.cpp
    ipc/DaemonClient.h
    ipc/DaemonClient.cpp
    models/FolderModel.h
    models/FolderModel.cpp
    models/ThreadListModel.h
    models/ThreadListModel.cpp
)

if(PELLIPER_USE_KDE)
    set_source_files_properties(kirigami-qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
    ecm_target_qml_sources(pelliper
        SOURCES
            kirigami-qml/Theme.qml
            kirigami-qml/Main.qml
            kirigami-qml/components/AppMenuBar.qml
            qml/components/ActionToolTip.qml
            qml/components/AppShortcuts.qml
            qml/components/AttachmentPreviewPopup.qml
            qml/components/ConfirmDeletePopup.qml
            qml/components/FolderDrawer.qml
            qml/components/FolderSidebar.qml
            qml/components/HtmlFallbackView.qml
            qml/components/HtmlWebView.qml
            qml/components/InlineBanner.qml
            qml/components/MessageListPane.qml
            qml/components/MessageViewPane.qml
            qml/components/MoveFolderPopup.qml
            qml/components/PlaceholderView.qml
            qml/components/RawSourceDialog.qml
            qml/components/ToastBanner.qml
            kirigami-qml/dialogs/AboutDialog.qml
            qml/dialogs/AccountSetupDialog.qml
            qml/dialogs/ComposerDialog.qml
            qml/dialogs/SettingsDialog.qml
            kirigami-qml/pages/LoadingPage.qml
            kirigami-qml/pages/MailPage.qml
            kirigami-qml/pages/WelcomePage.qml
            kirigami-qml/windows/MessageWindow.qml
            kirigami-qml/windows/ViewerWindow.qml
    )

    set_source_files_properties(../packaging/pelliper.notifyrc PROPERTIES QT_RESOURCE_ALIAS "pelliper.notifyrc")
    qt_add_resources(pelliper "pelliper_notifyrc"
        PREFIX "/knotifications6"
        FILES ../packaging/pelliper.notifyrc
    )

    target_compile_definitions(pelliper PRIVATE PELLIPER_USE_KDE=1)
else()
    file(GLOB_RECURSE PELLIPER_QT_QML_FILES CONFIGURE_DEPENDS
        RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        "qml/*.qml"
    )
    list(REMOVE_ITEM PELLIPER_QT_QML_FILES "qml/windows/CalendarWindow.qml" "qml/windows/ContactsWindow.qml")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/qml/Theme.qml")
        set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
    endif()

    qt_add_qml_module(pelliper
        URI "com.pelliper.app"
        VERSION 1.0
        RESOURCE_PREFIX "/qt/qml"
        QML_FILES ${PELLIPER_QT_QML_FILES}
    )
endif()

set_source_files_properties(../packaging/com.pelliper.Pelliper.svg PROPERTIES QT_RESOURCE_ALIAS "pelliper.svg")
qt_add_resources(pelliper "pelliper_icons"
    PREFIX "/icons"
    FILES ../packaging/com.pelliper.Pelliper.svg
)

target_compile_definitions(pelliper PRIVATE PELLIPER_VERSION="${PROJECT_VERSION}")

target_link_libraries(pelliper PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::DBus
)

if(PELLIPER_USE_KDE)
    target_link_libraries(pelliper PRIVATE
        KF6::Kirigami
        KF6::I18n
        KF6::I18nQml
        KF6::CoreAddons
        KF6::IconThemes
        KF6::Notifications
        KF6::DBusAddons
    )
endif()

if(Qt6WebEngineQuick_FOUND)
    target_sources(pelliper PRIVATE
        web/CidSchemeHandler.h
        web/CidSchemeHandler.cpp
    )
    target_link_libraries(pelliper PRIVATE Qt6::WebEngineQuick)
    target_compile_definitions(pelliper PRIVATE HAVE_WEBENGINE=1)
endif()

if(PELLIPER_USE_KDE)
    install(TARGETS pelliper ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
else()
    install(TARGETS pelliper RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

# Standalone Pelliper Calendar app
add_executable(pelliper-calendar
    calendar_main.cpp
    app/AppSettings.h
    app/AppSettings.cpp
    app/CalendarController.h
    app/CalendarController.cpp
    ipc/DaemonClient.h
    ipc/DaemonClient.cpp
)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(pelliper-calendar
    URI "com.pelliper.calendar"
    VERSION 1.0
    RESOURCE_PREFIX "/qt/qml"
    QML_FILES
        qml/Theme.qml
        qml/windows/CalendarWindow.qml
)

set_source_files_properties(../packaging/com.pelliper.Calendar.svg PROPERTIES QT_RESOURCE_ALIAS "pelliper-calendar.svg")
qt_add_resources(pelliper-calendar "pelliper_calendar_icons"
    PREFIX "/icons"
    FILES ../packaging/com.pelliper.Calendar.svg
)

target_compile_definitions(pelliper-calendar PRIVATE PELLIPER_VERSION="${PROJECT_VERSION}")

target_link_libraries(pelliper-calendar PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::DBus
)

if(PELLIPER_USE_KDE)
    install(TARGETS pelliper-calendar ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
else()
    install(TARGETS pelliper-calendar RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

# Standalone Pelliper Contacts app
add_executable(pelliper-contacts
    contacts_main.cpp
    app/AppSettings.h
    app/AppSettings.cpp
    app/ContactsController.h
    app/ContactsController.cpp
    ipc/DaemonClient.h
    ipc/DaemonClient.cpp
)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(pelliper-contacts
    URI "com.pelliper.contacts"
    VERSION 1.0
    RESOURCE_PREFIX "/qt/qml"
    QML_FILES
        qml/Theme.qml
        qml/windows/ContactsWindow.qml
)

set_source_files_properties(../packaging/com.pelliper.Contacts.svg PROPERTIES QT_RESOURCE_ALIAS "pelliper-contacts.svg")
qt_add_resources(pelliper-contacts "pelliper_contacts_icons"
    PREFIX "/icons"
    FILES ../packaging/com.pelliper.Contacts.svg
)

target_compile_definitions(pelliper-contacts PRIVATE PELLIPER_VERSION="${PROJECT_VERSION}")

target_link_libraries(pelliper-contacts PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::DBus
)

if(PELLIPER_USE_KDE)
    install(TARGETS pelliper-contacts ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
else()
    install(TARGETS pelliper-contacts RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
