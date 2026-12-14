cmake_minimum_required(VERSION 3.20)
cmake_policy(SET CMP0091 NEW)

set(SEAQUEST_VERSION "1.0.0" CACHE STRING "Numeric version (MAJOR.MINOR.PATCH)")
project(SeaQuest VERSION ${SEAQUEST_VERSION} LANGUAGES CXX)

set(SEAQUEST_VERSION_FULL "${PROJECT_VERSION}" CACHE STRING "Full display version (e.g. 1.0.4-feature-animations)")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Statically link the MSVC runtime (/MT in Release, /MTd in Debug) so the
# final executable does not require Visual Studio or VC++ Redistributable.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Fetch and build SFML 2.6.2 statically from source
include(FetchContent)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_USE_STATIC_STD_LIBS ON CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_TEST_SUITE OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG        2.6.2
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(SFML)

set(SEAQUEST_SOURCES
    SeaQuest/Action.cpp
    SeaQuest/Animation.cpp
    SeaQuest/Assets.cpp
    SeaQuest/Entity.cpp
    SeaQuest/EntityManager.cpp
    SeaQuest/GameEngine.cpp
    SeaQuest/GameSettings.cpp
    SeaQuest/HighScore.cpp
    SeaQuest/MusicPlayer.cpp
    SeaQuest/Scene.cpp
    SeaQuest/Scene_HighScores.cpp
    SeaQuest/Scene_Menu.cpp
    SeaQuest/Scene_Play.cpp
    SeaQuest/Scene_Settings.cpp
    SeaQuest/SeaQuest.cpp
    SeaQuest/SoundPlayer.cpp
    SeaQuest/Utilities.cpp
)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/SeaQuest/BuildVersion.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/BuildVersion.h"
    @ONLY
)

if(WIN32)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/SeaQuest/SeaQuest.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/SeaQuest.rc"
        @ONLY
    )
    list(APPEND SEAQUEST_SOURCES "${CMAKE_CURRENT_BINARY_DIR}/SeaQuest.rc")
endif()

# WIN32 subsystem hides the black console window behind the game
add_executable(SeaQuest WIN32 ${SEAQUEST_SOURCES})

target_compile_definitions(SeaQuest PRIVATE NOMINMAX)
target_include_directories(SeaQuest PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/installer"
    "${CMAKE_CURRENT_BINARY_DIR}"
)

target_link_libraries(SeaQuest PRIVATE
    sfml-graphics
    sfml-window
    sfml-audio
    sfml-system
)

if(WIN32)
    target_link_libraries(SeaQuest PRIVATE
        sfml-main
        shell32
        ole32
    )
endif()

# Determine OpenAL DLL path from fetched SFML sources
if(WIN32)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(SFML_OPENAL_DLL "${sfml_SOURCE_DIR}/extlibs/bin/x64/openal32.dll")
    else()
        set(SFML_OPENAL_DLL "${sfml_SOURCE_DIR}/extlibs/bin/x86/openal32.dll")
    endif()

    # Copy runtime files next to the built executable for direct testing
    add_custom_command(TARGET SeaQuest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SFML_OPENAL_DLL}"
            "$<TARGET_FILE_DIR:SeaQuest>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/config.json"
            "$<TARGET_FILE_DIR:SeaQuest>/config.json"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:SeaQuest>/assets"
        COMMENT "Copying OpenAL DLL, config.json, and assets next to SeaQuest.exe"
    )
endif()

# Clean install rules for packaging (portable ZIP and Inno Setup installer)
install(TARGETS SeaQuest RUNTIME DESTINATION .)
if(WIN32)
    install(FILES "${SFML_OPENAL_DLL}" DESTINATION .)
endif()
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/config.json" DESTINATION .)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets" DESTINATION .)
