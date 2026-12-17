cmake_minimum_required(VERSION 3.16)
project(XO_Games_Qt VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

file(GLOB GAME_LOGIC CONFIGURE_DEPENDS legacy_game_logic/*.cpp legacy_game_logic/*.h)

add_executable(XO_Games_Qt
    main.cpp
    gui/sound.h
    gui/mainwindow.h
    gui/mainwindow.cpp
    gui/gamesession.h
    gui/gamesession.cpp
    ${GAME_LOGIC}
)
target_include_directories(XO_Games_Qt PRIVATE legacy_game_logic)
target_link_libraries(XO_Games_Qt PRIVATE Qt6::Widgets)
if(WIN32)
    target_link_libraries(XO_Games_Qt PRIVATE winmm)  # sounds
endif()
set_target_properties(XO_Games_Qt PROPERTIES WIN32_EXECUTABLE ON)

# the dictionary must sit next to the program
configure_file(legacy_game_logic/dic.txt ${CMAKE_CURRENT_BINARY_DIR}/dic.txt COPYONLY)
