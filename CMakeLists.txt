cmake_minimum_required(VERSION 3.21)
project(flowboard VERSION 0.7.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Sql Network Quick QuickControls2)

add_library(flowcore STATIC
    src/core/Entities.cpp
    src/core/Store.cpp
    src/core/ZoneModel.cpp
    src/core/CardModel.cpp
    src/core/CardFilterModel.cpp
    src/core/Board.cpp
    src/net/HttpServer.cpp
    src/net/ApiServer.cpp
    src/net/SyncClient.cpp
)
target_include_directories(flowcore PUBLIC src)
target_link_libraries(flowcore PUBLIC Qt6::Core Qt6::Sql Qt6::Network)

qt_add_executable(flowboard
    src/main.cpp
    src/app/AppSettings.cpp
)
target_link_libraries(flowboard PRIVATE flowcore Qt6::Quick Qt6::QuickControls2)

set(QML_FILES
    qml/Main.qml
    qml/Theme.qml
    qml/TopBar.qml
    qml/BoardView.qml
    qml/ZoneView.qml
    qml/CardView.qml
    qml/CardDialog.qml
    qml/ZoneDialog.qml
    qml/SettingsDialog.qml
    qml/FlatButton.qml
)
qt_add_resources(flowboard "qml"
    PREFIX "/"
    BASE qml
    FILES ${QML_FILES}
)

set_target_properties(flowboard PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

include(CTest)
option(FLOWBOARD_TESTS "Build flowboard tests" ON)
if(FLOWBOARD_TESTS)
    find_package(Qt6 QUIET COMPONENTS Test)
    if(Qt6Test_FOUND)
        add_executable(tst_store tests/tst_store.cpp src/app/AppSettings.cpp)
        target_link_libraries(tst_store PRIVATE flowcore Qt6::Test)
        add_test(NAME tst_store COMMAND tst_store)

        add_executable(tst_carddrag tests/tst_carddrag.cpp)
        target_link_libraries(tst_carddrag PRIVATE Qt6::Quick Qt6::Test)
        qt_add_resources(tst_carddrag "carddrag_qml"
            PREFIX "/"
            BASE qml
            FILES qml/CardView.qml qml/Theme.qml
        )
        add_test(NAME tst_carddrag COMMAND tst_carddrag)
        set_tests_properties(tst_carddrag PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
    endif()

    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME sync_roundtrip
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/sync_roundtrip.py $<TARGET_FILE:flowboard>)
    endif()
endif()

include(GNUInstallDirs)

install(TARGETS flowboard RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES
    packaging/flowboard.desktop
    packaging/flowboard-server.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
install(FILES packaging/flowboard.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
)
install(FILES README.md AGENTS.md DESTINATION ${CMAKE_INSTALL_DOCDIR})
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DOCDIR} RENAME copyright)

set(CPACK_PACKAGE_NAME "flowboard")
set(CPACK_PACKAGE_VENDOR "flowboard")
set(CPACK_PACKAGE_CONTACT "Alexej Doronin <lyosha.doronin@gmail.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Плавающая канбан-доска задач на Qt Quick")
set(CPACK_PACKAGE_DESCRIPTION
    "flowboard — плавающая канбан-доска: плавающие зоны-панели, карточки задач, локальное хранилище SQLite и синхронизация с личным сервером (flowboard --serve)."
)
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/cyanidle/flowboard")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/packages")
set(CPACK_STRIP_FILES ON)

if(UNIX AND NOT APPLE)
    find_program(DPKG_SHLIBDEPS_EXECUTABLE dpkg-shlibdeps)
    if(DPKG_SHLIBDEPS_EXECUTABLE)
        set(CPACK_GENERATOR "DEB")
        set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
        set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
        set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
        set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
        set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Alexej Doronin <lyosha.doronin@gmail.com>")
        set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
        # QML/Qt-плагины shlibdeps не видит: SQL-драйвер и QML-модули перечислены явно
        set(CPACK_DEBIAN_PACKAGE_DEPENDS
            "libqt6sql6-sqlite, qml6-module-qtquick, qml6-module-qtquick-controls"
        )
    else()
        set(CPACK_GENERATOR "TGZ")
    endif()
endif()

include(CPack)
