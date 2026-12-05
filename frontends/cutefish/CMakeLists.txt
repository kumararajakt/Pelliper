cmake_minimum_required(VERSION 3.20)
project(pelliper-cutefish VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(CutefishToolkit REQUIRED)
find_package(litehtml REQUIRED)

add_library(pelliper-cutefish-core STATIC
    src/core/UnixSocketClient.cpp
    src/core/SettingsStore.cpp
    src/core/AppState.cpp
    src/core/DbusNotifier.cpp
)

target_include_directories(pelliper-cutefish-core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(pelliper-cutefish-core PUBLIC
    Cutefish::ToolkitBase
)

add_executable(pelliper-cutefish
    src/main.cpp
    src/html/HtmlCanvasView.cpp
    src/ui/FolderSidebar.cpp
    src/ui/ThreadListPane.cpp
    src/ui/MessageViewPane.cpp
    src/ui/ComposerDialog.cpp
    src/ui/AccountSetupDialog.cpp
    src/ui/SettingsDialog.cpp
    src/ui/MainWindow.cpp
)

target_link_libraries(pelliper-cutefish PRIVATE
    pelliper-cutefish-core
    Cutefish::Toolkit
    litehtml
)

include(GNUInstallDirs)
install(TARGETS pelliper-cutefish RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ../../packaging/cutefish/com.pelliper.PelliperCutefish.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES ../../packaging/cutefish/com.pelliper.PelliperCutefish.metainfo.xml
        DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES ../../packaging/com.pelliper.Pelliper.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
        RENAME com.pelliper.PelliperCutefish.svg)
