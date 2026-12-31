add_executable(pelliper_tests
    test_pelliper.cpp
    ../src/app/AppSettings.h
    ../src/app/AppSettings.cpp
    ../src/app/AvatarImageProvider.h
    ../src/app/AvatarImageProvider.cpp
    ../src/app/CalendarController.h
    ../src/app/CalendarController.cpp
    ../src/app/ContactsController.h
    ../src/app/ContactsController.cpp
    ../src/app/MessageController.h
    ../src/app/MessageController.cpp
    ../src/ipc/DaemonClient.h
    ../src/ipc/DaemonClient.cpp
    ../src/models/FolderModel.h
    ../src/models/FolderModel.cpp
    ../src/models/ThreadListModel.h
    ../src/models/ThreadListModel.cpp
)

target_include_directories(pelliper_tests PRIVATE "${CMAKE_SOURCE_DIR}/src")

target_link_libraries(pelliper_tests PRIVATE
    Qt6::Test
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::Network
    Qt6::DBus
)

if(Qt6WebEngineQuick_FOUND)
    target_sources(pelliper_tests PRIVATE
        ../src/web/CidSchemeHandler.h
        ../src/web/CidSchemeHandler.cpp
    )
    target_link_libraries(pelliper_tests PRIVATE Qt6::WebEngineQuick)
    target_compile_definitions(pelliper_tests PRIVATE HAVE_WEBENGINE=1)
endif()

add_test(NAME pelliper_tests COMMAND pelliper_tests)
set_tests_properties(pelliper_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
