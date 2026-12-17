cmake_minimum_required(VERSION 3.16)
project(tide-island-config-app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

include(GNUInstallDirs)

find_package(Qt6 REQUIRED COMPONENTS
    DBus
    Gui
    Qml
    Quick
    QuickControls2
    QuickDialogs2
)

qt_add_executable(tide-island-config-app
    main.cpp
    backend.hpp
    backend.cpp
    resources.qrc
)

target_link_libraries(tide-island-config-app PRIVATE
    Qt6::DBus
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/config_app_tests.cpp")
        add_executable(tide_island_config_app_tests
            tests/config_app_tests.cpp
            backend.hpp
            backend.cpp
        )

        target_include_directories(tide_island_config_app_tests PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
        )

        target_link_libraries(tide_island_config_app_tests PRIVATE
            Qt6::DBus
            Qt6::Gui
            Qt6::Test
        )

        # A private bus stands in for the system bus; the test adds activatable services to
        # XDG_DATA_HOME/dbus-1/services.
        find_program(DBUS_RUN_SESSION_EXECUTABLE NAMES dbus-run-session REQUIRED)
        add_test(NAME tide_island_config_app
            COMMAND "${CMAKE_COMMAND}" -E env "XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/config-app-test-data"
                "${DBUS_RUN_SESSION_EXECUTABLE}" -- "$<TARGET_FILE:tide_island_config_app_tests>"
        )
    endif()
endif()

set_source_files_properties(Theme.qml ConfigStore.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(tide-island-config-app
    URI TideIsland
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml

    QML_FILES
        Main.qml
        Theme.qml
        ConfigStore.qml
        PagePanel.qml
        ConfigTextField.qml
        HiddenPathDialog.qml
        General.qml
        WallpaperSettings.qml
        ColorPalette.qml
        TlpSettings.qml
        WeatherSettings.qml
        FontSettings.qml
        Interaction.qml
)

install(TARGETS tide-island-config-app
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/TideIsland
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/qt6/qml
    PATTERN "*.qrc" EXCLUDE
)

install(FILES tide-island-config.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)

if(BUILD_TESTING)
    add_test(NAME tide_island_config_qml
        COMMAND tide-island-config-app --validate-qml
    )
    set_tests_properties(tide_island_config_qml PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endif()
