cmake_minimum_required(VERSION 3.21)
project(flowboard VERSION 0.1.0 LANGUAGES CXX)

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

qt_add_executable(flowboard src/main.cpp)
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
        add_executable(tst_store tests/tst_store.cpp)
        target_link_libraries(tst_store PRIVATE flowcore Qt6::Test)
        add_test(NAME tst_store COMMAND tst_store)
    endif()

    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME sync_roundtrip
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/sync_roundtrip.py $<TARGET_FILE:flowboard>)
    endif()
endif()
