cmake_minimum_required(VERSION 3.15)
project(DungeonExpedition CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(DUNGEON_GUI "Build the SFML graphical front end (downloads SFML on the first configure)" ON)

file(GLOB SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_executable(DungeonExpedition ${SOURCES})

if(MSVC)
    target_compile_options(DungeonExpedition PRIVATE /W4 /utf-8)
else()
    target_compile_options(DungeonExpedition PRIVATE -Wall -Wextra)
endif()

if(DUNGEON_GUI)
    include(FetchContent)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.0.2
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(SFML)
    target_link_libraries(DungeonExpedition PRIVATE SFML::Graphics)
    target_compile_definitions(DungeonExpedition PRIVATE
        DUNGEON_GUI
        DUNGEON_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")

    add_custom_command(TARGET DungeonExpedition POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:DungeonExpedition>/assets)
endif()
