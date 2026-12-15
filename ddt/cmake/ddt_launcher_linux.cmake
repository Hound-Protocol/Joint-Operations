# Joint Operations launcher, native Linux build: jo-launcher (SDL2 + OpenGL 3 + Dear ImGui) on the same launcher core and
# the same pages as the Windows DiamondDogsTogether.exe. The Windows source files are not changed: the core is built
# against a small Win32 compatibility layer (native/launcher/linux/compat/windows.h, win32_shim.cpp) and a Linux Env
# (core_env_linux.cpp). See Lexicon/linux-launcher.md.
if(NOT (UNIX AND NOT APPLE))
  return()
endif()
option(DDT_BUILD_LINUX_LAUNCHER "Build jo-launcher, the native Linux launcher (needs SDL2)" ON)
if(NOT DDT_BUILD_LINUX_LAUNCHER)
  return()
endif()
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
  pkg_check_modules(DDT_SDL2 QUIET IMPORTED_TARGET sdl2)
endif()
if(NOT TARGET PkgConfig::DDT_SDL2)
  message(STATUS "jo-launcher: SDL2 not found (libsdl2-dev); the native Linux launcher is not built")
  return()
endif()
find_package(Threads REQUIRED)

set(_jo_dir "${CMAKE_CURRENT_BINARY_DIR}/generated/jo-linux")
file(MAKE_DIRECTORY "${_jo_dir}")
configure_file(native/launcher/ddt_launcher_version.h.in "${_jo_dir}/ddt_launcher_version.h" @ONLY)

# Embedded files: name | C++ symbol | source file | CRLF->LF   (the same rule the Windows archive library uses)
set(_jo_embedded
  "four_player_controller|kFourPlayerControllerFpkd|native/launcher/assets/mgs_coop_four_player_controller.fpkd.bin|0"
  "scarf_controller|kScarfControllerFpkd|native/launcher/assets/mgs_coop_two_player_scarf_controller.fpkd.bin|0"
  "archive_probe|kArchiveProbeLua|lua/coop/archive_probe.lua|1"
  "logo|kLogoPng|native/launcher/resources/ddt_logo.png|0")
set(_jo_headers)
foreach(_item IN LISTS _jo_embedded)
  string(REPLACE "|" ";" _f "${_item}")
  list(GET _f 0 _name)
  list(GET _f 1 _symbol)
  list(GET _f 2 _input)
  list(GET _f 3 _lf)
  set(_header "${_jo_dir}/ddt_asset_${_name}.hpp")
  add_custom_command(
    OUTPUT "${_header}"
    COMMAND "${CMAKE_COMMAND}" "-DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/${_input}" "-DOUTPUT=${_header}" "-DSYMBOL=${_symbol}"
            "-DTEXT_LF=${_lf}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ddt_embed.cmake"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${_input}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ddt_embed.cmake"
    COMMENT "Embedding ${_input}"
    VERBATIM)
  list(APPEND _jo_headers "${_header}")
endforeach()

set(_jo_tier "")
if(DEFINED ENV{MGS_COOP_TIER_TAG} AND "$ENV{MGS_COOP_TIER_TAG}" MATCHES "^(bronze|silver|platinum|release)-[0-9]+[a-z]?$")
  set(_jo_tier "$ENV{MGS_COOP_TIER_TAG}")
endif()
message(STATUS "jo-launcher tier tag '${_jo_tier}'")

# 1. The Win32 compatibility layer (every launcher source of this build sees it first and gets the MSVC names).
add_library(jo_win32_shim STATIC native/launcher/linux/win32_shim.cpp)
target_include_directories(jo_win32_shim PUBLIC native/launcher/linux/compat)
target_compile_definitions(jo_win32_shim PUBLIC UNICODE _UNICODE DDT_LINUX_NATIVE)
target_compile_options(jo_win32_shim PUBLIC -include "${CMAKE_CURRENT_SOURCE_DIR}/native/launcher/linux/compat/msvc_names.h")
target_compile_options(jo_win32_shim PRIVATE -Wall -Wextra)

# 2. The archive utilities and the runtime .dat builder (they build the player's local archive from their own game).
add_library(jo_archive STATIC
  native/launcher/crc32.cpp native/launcher/file_io.cpp native/launcher/fox2.cpp native/launcher/fpk.cpp native/launcher/hash.cpp
  native/launcher/inflate.cpp native/launcher/qar.cpp native/launcher/runtime_dat.cpp native/launcher/zip.cpp ${_jo_headers})
target_include_directories(jo_archive PUBLIC native PRIVATE "${_jo_dir}")
target_link_libraries(jo_archive PUBLIC jo_win32_shim)
target_compile_options(jo_archive PRIVATE -Wall -Wextra)

# 2b. The three small co-op sources the launcher core uses (join codes, link crypto, reason texts), without the rest of
# mgs_coop_core (its other files are the game-side loader and are not part of the launcher).
add_library(jo_coop_slice STATIC native/steam_join_code.cpp native/link_crypto.cpp native/coop_reason_text.cpp)
target_include_directories(jo_coop_slice PUBLIC native/include)
target_compile_options(jo_coop_slice PRIVATE -Wall -Wextra)

# 3. The launcher core and its Linux Env.
add_library(jo_core STATIC
  native/launcher/core/core_env_linux.cpp native/launcher/core/core_localtest_linux.cpp native/launcher/core/core_install.cpp native/launcher/core/core_json.cpp
  native/launcher/core/core_localtest.cpp native/launcher/core/core_log.cpp native/launcher/core/core_model.cpp
  native/launcher/core/core_package_install.cpp native/launcher/core/core_tier.cpp native/launcher/core/core_paths.cpp
  native/launcher/core/core_saves.cpp native/launcher/core/core_selftest.cpp native/launcher/core/core_session.cpp
  native/launcher/core/core_steam_env.cpp native/launcher/core/core_steam_locate.cpp native/launcher/core/core_text.cpp
  native/launcher/core/core_update.cpp native/launcher/core/core_util.cpp native/launcher/launcher_join_code.cpp)
target_include_directories(jo_core PUBLIC native native/launcher native/launcher/core)
target_link_libraries(jo_core PUBLIC jo_archive jo_coop_slice PkgConfig::DDT_SDL2 Threads::Threads)
target_compile_definitions(jo_core PRIVATE "DDT_CORE_VERSION=\"${PROJECT_VERSION}\"" "DDT_CORE_BUILD_ID=\"${MGS_COOP_BUILD_ID}\""
                           "DDT_TIER_TAG=\"${_jo_tier}\"")
target_compile_options(jo_core PRIVATE -Wall -Wextra)

# 4. The pages' logic and the simulated model.
add_library(jo_launcher_logic STATIC native/launcher/launcher_ui_logic.cpp native/launcher/launcher_model_mock.cpp
            native/launcher/launcher_entry.cpp)
target_include_directories(jo_launcher_logic PUBLIC native/launcher "${_jo_dir}")
target_link_libraries(jo_launcher_logic PUBLIC jo_core)
target_compile_options(jo_launcher_logic PRIVATE -Wall -Wextra -Wno-missing-field-initializers)

# 5. Dear ImGui with the SDL2 and OpenGL 3 backends.
add_library(jo_imgui STATIC third_party/imgui/imgui.cpp third_party/imgui/imgui_draw.cpp third_party/imgui/imgui_tables.cpp
            third_party/imgui/imgui_widgets.cpp third_party/imgui/backends/imgui_impl_sdl2.cpp
            third_party/imgui/backends/imgui_impl_opengl3.cpp)
target_include_directories(jo_imgui PUBLIC third_party/imgui)
target_link_libraries(jo_imgui PUBLIC PkgConfig::DDT_SDL2 ${CMAKE_DL_LIBS})

# 6. The program.
add_executable(jo_launcher native/launcher/launcher_main_linux.cpp native/launcher/launcher_app.cpp native/launcher/launcher_theme.cpp
               native/launcher/launcher_fonts_data.cpp native/launcher/linux/png_io.cpp ${_jo_headers})
set_target_properties(jo_launcher PROPERTIES OUTPUT_NAME jo-launcher)
target_include_directories(jo_launcher PRIVATE native/launcher/linux "${_jo_dir}" native/launcher/resources)
target_link_libraries(jo_launcher PRIVATE jo_launcher_logic jo_imgui)
target_compile_options(jo_launcher PRIVATE -Wall -Wextra)
# One file that runs on the player's distribution: the C++ runtime travels inside it; SDL2 is the system's.
target_link_options(jo_launcher PRIVATE -static-libstdc++ -static-libgcc)

# 7. Host tests: the same cases the Windows build runs, here against the Linux core.
enable_testing()
add_executable(jo_steam_locate_host_tests tests/steam_locate_host.cpp native/launcher/core/core_steam_locate.cpp)
target_include_directories(jo_steam_locate_host_tests PRIVATE native/launcher/core tests)
target_compile_options(jo_steam_locate_host_tests PRIVATE -Wall -Wextra)
add_test(NAME jo_steam_locate_host_tests COMMAND jo_steam_locate_host_tests)
add_executable(jo_tier_host_tests tests/tier_host.cpp native/launcher/core/core_tier.cpp)
target_include_directories(jo_tier_host_tests PRIVATE native/launcher/core)
target_compile_options(jo_tier_host_tests PRIVATE -Wall -Wextra)
add_test(NAME jo_tier_host_tests COMMAND jo_tier_host_tests)
add_executable(jo_linux_shim_tests tests/linux_shim_tests.cpp)
target_include_directories(jo_linux_shim_tests PRIVATE native/launcher/core)
target_link_libraries(jo_linux_shim_tests PRIVATE jo_core)
target_compile_options(jo_linux_shim_tests PRIVATE -Wall -Wextra)
add_test(NAME jo_linux_shim_tests COMMAND jo_linux_shim_tests)
