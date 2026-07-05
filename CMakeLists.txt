cmake_minimum_required(VERSION 3.28...3.30)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/bootstrap.cmake" NO_POLICY_SCOPE)

project(${_name} VERSION ${_version})

option(ENABLE_FRONTEND_API "Use obs-frontend-api for UI functionality" ON)
option(ENABLE_QT "Use Qt functionality" ON)

include(compilerconfig)
include(defaults)
include(helpers)

add_library(${CMAKE_PROJECT_NAME} MODULE)
target_compile_features(${CMAKE_PROJECT_NAME} PRIVATE cxx_std_17)

find_package(libobs REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::libobs)

if(ENABLE_FRONTEND_API)
  find_package(obs-frontend-api REQUIRED)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::obs-frontend-api)
endif()

if(ENABLE_QT)
  find_package(Qt6 COMPONENTS Widgets Core)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Qt6::Core Qt6::Widgets)
  target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE QT_NO_VERSION_TAGGING)
  if(APPLE)
    target_link_options(${CMAKE_PROJECT_NAME} PRIVATE LINKER:-U,_qt_version_tag_6_8)
  endif()
  target_compile_options(
    ${CMAKE_PROJECT_NAME}
    PRIVATE $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-quoted-include-in-framework-header -Wno-comma>
  )
  set_target_properties(
    ${CMAKE_PROJECT_NAME}
    PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON
  )
endif()

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE src)

target_sources(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
    src/plugin-main.cpp
    src/aura_app.cpp
    src/aura_app.hpp
    src/core/aura_config.cpp
    src/core/aura_config.hpp
    src/core/aura_error.cpp
    src/core/aura_error.hpp
    src/core/clip_scanner.cpp
    src/core/clip_scanner.hpp
    src/core/playback_controller.cpp
    src/core/playback_controller.hpp
    src/core/playback_state.hpp
    src/core/random_selector.cpp
    src/core/random_selector.hpp
    src/obs/obs_media_source_adapter.cpp
    src/obs/obs_media_source_adapter.hpp
    src/obs/obs_hotkey_adapter.cpp
    src/obs/obs_hotkey_adapter.hpp
    src/obs/obs_scene_adapter.cpp
    src/obs/obs_scene_adapter.hpp
    src/storage/config_store.cpp
    src/storage/config_store.hpp
    src/storage/recent_history_store.cpp
    src/storage/recent_history_store.hpp
    src/ui/aura_dialog.cpp
    src/ui/aura_dialog.hpp
    src/ui/status_presenter.cpp
    src/ui/status_presenter.hpp
)

set_target_properties_plugin(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME "${_name}")
