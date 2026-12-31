cmake_minimum_required(VERSION 3.20)
project(pelliper VERSION 0.1.8 LANGUAGES CXX)

option(PELLIPER_USE_KDE "Build with KDE Frameworks and Kirigami UI" OFF)

if(PELLIPER_USE_KDE)
    find_package(ECM 6.0.0 REQUIRED NO_MODULE)
    set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

    include(KDEInstallDirs)
    include(KDECMakeSettings)
    include(KDECompilerSettings NO_POLICY_SCOPE)
    include(ECMFindQmlModule)
    include(ECMQmlModule)
    include(FeatureSummary)
else()
    include(GNUInstallDirs)
    include(FeatureSummary)
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOUIC ON)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Qml
    Quick
    QuickControls2
    Network
    DBus
)

if(NOT PELLIPER_USE_KDE AND POLICY QTP0001)
    qt_policy(SET QTP0001 NEW)
endif()

find_package(Qt6WebEngineQuick QUIET)

if(PELLIPER_USE_KDE)
    find_package(KF6 REQUIRED COMPONENTS
        Kirigami
        I18n
        CoreAddons
        IconThemes
        Notifications
        QQC2DesktopStyle
        DBusAddons
    )

    ecm_find_qmlmodule(org.kde.kirigami REQUIRED)
endif()

add_subdirectory(src)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6Test QUIET)
    if(Qt6Test_FOUND)
        add_subdirectory(tests)
    endif()
endif()

# Optional convenience target to build the Rust daemon submodule
find_program(CARGO_EXECUTABLE cargo)
if(CARGO_EXECUTABLE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/daemon/Cargo.toml")
    add_custom_target(pelliper-daemon
        COMMAND ${CARGO_EXECUTABLE} build
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/daemon"
        COMMENT "Building pelliper-daemon (Rust)"
    )
endif()

if(PELLIPER_USE_KDE)
    install(PROGRAMS packaging/com.pelliper.Pelliper.desktop DESTINATION ${KDE_INSTALL_APPDIR})
    install(PROGRAMS packaging/com.pelliper.Calendar.desktop DESTINATION ${KDE_INSTALL_APPDIR})
    install(PROGRAMS packaging/com.pelliper.Contacts.desktop DESTINATION ${KDE_INSTALL_APPDIR})
    install(FILES packaging/com.pelliper.Pelliper.metainfo.xml DESTINATION ${KDE_INSTALL_METAINFODIR})
    install(FILES packaging/pelliper.notifyrc DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})
    install(FILES packaging/com.pelliper.Pelliper.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)
    install(FILES packaging/com.pelliper.Calendar.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)
    install(FILES packaging/com.pelliper.Contacts.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)
else()
    install(PROGRAMS packaging/com.pelliper.Pelliper.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(PROGRAMS packaging/com.pelliper.Calendar.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(PROGRAMS packaging/com.pelliper.Contacts.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES packaging/com.pelliper.Pelliper.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    install(FILES packaging/com.pelliper.Pelliper.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
    install(FILES packaging/com.pelliper.Calendar.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
    install(FILES packaging/com.pelliper.Contacts.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif()

feature_summary(WHAT ALL INCLUDE_QUIET_PACKAGES FATAL_ON_MISSING_REQUIRED_PACKAGES)
