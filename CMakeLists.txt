cmake_minimum_required(VERSION 3.16)
project(DayPlanner LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Network)

set(SOURCES
    main.cpp
    src/core/newsclient.cpp
    src/core/cityresolver.cpp
    src/core/eventimporter.cpp
    src/core/eventrepository.cpp
    src/core/logger.cpp
    src/core/weatherclient.cpp
    src/models/eventmodel.cpp
    src/widgets/daytimelinewidget.cpp
    src/windows/eventdialog.cpp
    src/windows/mainwindow.cpp
    src/windows/newsdialog.cpp
)

set(HEADERS
    src/core/cityresolver.h
    src/core/event.h
    src/core/eventimporter.h
    src/core/eventrepository.h
    src/core/logger.h
    src/core/weatherclient.h
    src/models/eventmodel.h
    src/widgets/daytimelinewidget.h
    src/windows/eventdialog.h
    src/windows/mainwindow.h
    src/core/newsclient.h
    src/windows/newsdialog.h
)

add_executable(DayPlanner
    ${SOURCES}
    ${HEADERS}
    DayPlanner.qrc
)

target_include_directories(DayPlanner PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(DayPlanner PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
)

if(WIN32)
    set_target_properties(DayPlanner PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# === ТЕСТЫ ===
enable_testing()

find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(test_eventrepository
    tests/test_eventrepository.cpp
    src/core/eventrepository.cpp
    src/core/event.h
    src/core/eventrepository.h
)

target_include_directories(test_eventrepository PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(test_eventrepository PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Test
)

add_test(NAME test_eventrepository COMMAND test_eventrepository)

set_tests_properties(test_eventrepository PROPERTIES
    ENVIRONMENT "PATH=C:/Qt/6.8.3/msvc2022_64/bin;$ENV{PATH}"
)