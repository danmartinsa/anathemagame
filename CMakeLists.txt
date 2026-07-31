cmake_minimum_required(VERSION 3.24)

project(
    fleshgolem
    VERSION 0.1.0
    DESCRIPTION
        "Fleshgolem: Anathema"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(
    fleshgolem_USE_SYSTEM_SDL3
    "Prefer an installed SDL3 package before fetching it"
    ON
)
option(
    fleshgolem_USE_SYSTEM_ENTT
    "Prefer an installed EnTT package before fetching it"
    ON
)
option(
    fleshgolem_USE_SYSTEM_GLM
    "Prefer an installed GLM package before fetching it"
    ON
)
option(
    fleshgolem_USE_SYSTEM_SDL3_TTF
    "Prefer an installed SDL3_ttf package before fetching it"
    ON
)
option(
    fleshgolem_USE_SYSTEM_NLOHMANN_JSON
    "Prefer an installed nlohmann_json package before fetching it"
    ON
)

if(fleshgolem_USE_SYSTEM_SDL3)
  find_package(SDL3 3.4.4 CONFIG QUIET)
endif()

if(fleshgolem_USE_SYSTEM_ENTT)
  find_package(EnTT CONFIG QUIET)
endif()

if(fleshgolem_USE_SYSTEM_GLM)
  find_package(glm CONFIG QUIET)
endif()

if(fleshgolem_USE_SYSTEM_SDL3_TTF)
  find_package(SDL3_ttf 3.2.2 CONFIG QUIET)
endif()

if(fleshgolem_USE_SYSTEM_NLOHMANN_JSON)
  find_package(nlohmann_json CONFIG QUIET)
endif()

if(NOT SDL3_FOUND OR NOT EnTT_FOUND OR NOT glm_FOUND OR NOT SDL3_ttf_FOUND OR NOT nlohmann_json_FOUND)
  include(FetchContent)
endif()

if(NOT SDL3_FOUND)
  set(SDL_SHARED ON CACHE BOOL "" FORCE)
  set(SDL_STATIC OFF CACHE BOOL "" FORCE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  set(SDL_TESTS OFF CACHE BOOL "" FORCE)

  FetchContent_Declare(
        SDL3
        URL
            https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.4.tar.gz
    )

  FetchContent_MakeAvailable(SDL3)
endif()

if(NOT EnTT_FOUND)
  FetchContent_Declare(
        EnTT
        GIT_REPOSITORY https://github.com/skypjack/entt.git
        GIT_TAG v3.16.0
        GIT_SHALLOW TRUE
    )

  FetchContent_MakeAvailable(EnTT)
endif()

if(NOT glm_FOUND)
  FetchContent_Declare(
        glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG 1.0.1
        GIT_SHALLOW TRUE
    )

  FetchContent_MakeAvailable(glm)
endif()

if(NOT SDL3_ttf_FOUND)
  set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
  set(SDLTTF_SAMPLES OFF CACHE BOOL "" FORCE)
  set(SDLTTF_INSTALL OFF CACHE BOOL "" FORCE)

  FetchContent_Declare(
        SDL3_ttf
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
        GIT_TAG release-3.2.2
        GIT_SHALLOW TRUE
        GIT_SUBMODULES_RECURSE TRUE
    )

  FetchContent_MakeAvailable(SDL3_ttf)
endif()

if(NOT nlohmann_json_FOUND)
  set(JSON_BuildTests OFF CACHE INTERNAL "")

  FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.3
        GIT_SHALLOW TRUE
    )

  FetchContent_MakeAvailable(nlohmann_json)
endif()

add_executable(
    fleshgolem
    src/engine/application.cpp
    src/engine/atlas.cpp
    src/engine/draw.cpp
    src/engine/input.cpp
    src/engine/text.cpp
    src/engine/texture.cpp
    src/game/game.cpp
    src/game/resources/resources.cpp
    src/main.cpp
)

target_include_directories(fleshgolem PRIVATE src)
target_compile_options(fleshgolem PRIVATE -Wall -Wextra -Wpedantic)

target_link_libraries(
    fleshgolem
    PRIVATE EnTT::EnTT SDL3::SDL3 SDL3_ttf::SDL3_ttf glm::glm nlohmann_json::nlohmann_json
)

if(CMAKE_EXPORT_COMPILE_COMMANDS)
  file(
        CREATE_LINK
            "${CMAKE_BINARY_DIR}/compile_commands.json"
            "${CMAKE_SOURCE_DIR}/compile_commands.json"
        SYMBOLIC
    )
endif()
