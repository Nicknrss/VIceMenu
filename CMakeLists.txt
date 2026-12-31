cmake_minimum_required(VERSION 3.20)
project(VIceMenu CXX RC)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "O VIceMenu compila com MSVC x64. Use build.ps1.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
# /GT e threadSafeInit-: a fibra do script pode continuar em outra thread do jogo.
add_compile_options(/utf-8 /EHsc /GT /Zc:threadSafeInit-
  "$<$<NOT:$<STREQUAL:$<TARGET_PROPERTY:NAME>,bogdy>>:/W4;/WX;/permissive->")  # o código do Bogdy compila com os avisos dele
add_compile_definitions(UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
add_link_options(/Brepro)

set(HOOK ${CMAKE_SOURCE_DIR}/third_party/vicehook)
set(HOOK_LIB ${CMAKE_BINARY_DIR}/ViceHook.lib)
add_custom_command(OUTPUT ${HOOK_LIB}
  COMMAND ${CMAKE_AR} /nologo /def:${HOOK}/ViceHook.def /machine:x64 /out:${HOOK_LIB}
  DEPENDS ${HOOK}/ViceHook.def VERBATIM)
add_custom_target(hook_lib DEPENDS ${HOOK_LIB})

# O que o menu, o VIceMenu.exe e os testes usam em comum. Não depende do ViceHook.
add_library(core STATIC
  src/core/files.cpp src/config/ini.cpp src/i18n/texts.cpp src/input/shortcut.cpp
  src/ui/canvas.cpp src/ui/text_metrics.cpp src/ui/theme.cpp)
target_include_directories(core PUBLIC src)
target_link_libraries(core PUBLIC dwrite)

# O menu do Bogdy, com os nossos encaixes marcados com "VIceMenu:"
file(GLOB BASE_FILES CONFIGURE_DEPENDS src/menu/*.cpp)
add_library(bogdy OBJECT ${BASE_FILES})
target_compile_options(bogdy PRIVATE /W2)
target_include_directories(bogdy SYSTEM PRIVATE ${HOOK}/inc)
target_include_directories(bogdy PRIVATE src src/menu src/menu/include)

add_library(vicemenu MODULE $<TARGET_OBJECTS:bogdy> src/menu/bogdymenu.rc src/core/hook.cpp src/vice/look.cpp src/vice/codex.cpp)
set_target_properties(vicemenu PROPERTIES OUTPUT_NAME VIceMenu SUFFIX .asi PREFIX "")
target_include_directories(vicemenu SYSTEM PRIVATE ${HOOK}/inc)
target_include_directories(vicemenu PRIVATE src/menu src/menu/include)
target_link_libraries(vicemenu PRIVATE core ${HOOK_LIB} delayimp user32 gdi32 version ws2_32)
target_link_options(vicemenu PRIVATE /DELAYLOAD:ViceHook.dll)
add_dependencies(vicemenu hook_lib)

# --- Pacote: o que vai para a pasta de mods, em build/package ---
file(GLOB_RECURSE DATA_FILES RELATIVE ${CMAKE_SOURCE_DIR}/data CONFIGURE_DEPENDS data/VIceMenu/*)
set(PACKAGE ${CMAKE_BINARY_DIR}/package)
set(PACKAGE_NAMES VIceMenu.asi ViceHook.dll)
set(PACKAGE_SOURCES $<TARGET_FILE:vicemenu> ${HOOK}/bin/ViceHook.dll)
foreach(file ${DATA_FILES})
  list(APPEND PACKAGE_NAMES ${file})
  list(APPEND PACKAGE_SOURCES ${CMAKE_SOURCE_DIR}/data/${file})
endforeach()
foreach(pair "VIceMenu.txt|LICENSE" "ViceHook.txt|third_party/vicehook/LICENSE"
             "MinHook.txt|third_party/vicehook/LICENSE-minhook.txt" "NativeDB.md|third_party/vicehook/NOTICE.md"
             "BogdyMenu.txt|third_party/bogdy-menu-LICENSE" "BogdyMenu-credits.txt|third_party/bogdy-menu-NOTICE.txt" "LeonidaMap.txt|third_party/leonida-map-LICENSE")
  string(REPLACE "|" ";" pair ${pair})
  list(GET pair 0 name)
  list(GET pair 1 source)
  list(APPEND PACKAGE_NAMES VIceMenu/licenses/${name})
  list(APPEND PACKAGE_SOURCES ${CMAKE_SOURCE_DIR}/${source})
endforeach()

set(PACKAGE_COPY "")
set(PACKAGE_RC "")
set(PACKAGE_LIST "")
set(id 1000)
foreach(name source IN ZIP_LISTS PACKAGE_NAMES PACKAGE_SOURCES)
  math(EXPR id "${id} + 1")
  get_filename_component(folder ${PACKAGE}/${name} DIRECTORY)
  list(APPEND PACKAGE_COPY COMMAND ${CMAKE_COMMAND} -E make_directory ${folder} COMMAND ${CMAKE_COMMAND} -E copy ${source} ${PACKAGE}/${name})
  string(APPEND PACKAGE_RC "${id} RCDATA \"${PACKAGE}/${name}\"\n")
  string(APPEND PACKAGE_LIST "${name}\n")
endforeach()
file(CONFIGURE OUTPUT package.rc CONTENT "${PACKAGE_RC}" @ONLY)
file(CONFIGURE OUTPUT package.txt CONTENT "${PACKAGE_LIST}" @ONLY)
set(PACKAGE_DEPENDS ${PACKAGE_SOURCES})
list(POP_FRONT PACKAGE_DEPENDS)
add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/package.stamp
  COMMAND ${CMAKE_COMMAND} -E rm -rf ${PACKAGE} ${PACKAGE_COPY}
  COMMAND ${CMAKE_COMMAND} -E touch ${CMAKE_BINARY_DIR}/package.stamp
  DEPENDS vicemenu ${PACKAGE_DEPENDS} ${CMAKE_BINARY_DIR}/package.txt VERBATIM)
add_custom_target(package_files ALL DEPENDS ${CMAKE_BINARY_DIR}/package.stamp)

# --- VIceMenu.exe: liga o menu nos ports sem o VIceStation ---
add_library(app STATIC src/app/ports.cpp src/app/install.cpp src/app/window_view.cpp)
target_link_libraries(app PUBLIC core)
add_executable(vicemenu_app WIN32 src/app/main.cpp src/app/app.rc src/app/app.manifest)
set_target_properties(vicemenu_app PROPERTIES OUTPUT_NAME VIceMenu)
target_include_directories(vicemenu_app PRIVATE src ${CMAKE_BINARY_DIR} assets)
target_link_libraries(vicemenu_app PRIVATE app d2d1 dwmapi ole32 shell32 user32 windowscodecs)
set_source_files_properties(src/app/app.rc PROPERTIES OBJECT_DEPENDS
  "${CMAKE_BINARY_DIR}/package.stamp;${CMAKE_SOURCE_DIR}/assets/vicemenu.ico;${CMAKE_SOURCE_DIR}/src/core/version.h")
add_dependencies(vicemenu_app package_files)

# --- Testes, sem o jogo ---
enable_testing()
add_library(painter STATIC tests/painter.cpp)
target_link_libraries(painter PUBLIC core d2d1 windowscodecs ole32)

add_executable(unit tests/unit.cpp tests/unit_app.cpp)
target_link_libraries(unit PRIVATE painter app)
add_test(NAME unit COMMAND unit ${CMAKE_SOURCE_DIR} ${HOOK}/bin/ViceHook.dll)

add_library(fake_hook SHARED tests/fake_hook.cpp)
set_target_properties(fake_hook PROPERTIES OUTPUT_NAME ViceHook
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/fake ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/fake)
target_compile_definitions(fake_hook PRIVATE VICEHOOK_BUILDING)
target_include_directories(fake_hook SYSTEM PRIVATE ${HOOK}/inc)
target_link_libraries(fake_hook PRIVATE painter)

add_executable(shots tests/shots.cpp)  # as telas do README, ver tools/make_shots.py
target_link_libraries(shots PRIVATE core user32)
add_executable(e2e tests/e2e.cpp)
target_link_libraries(e2e PRIVATE core user32)
add_custom_command(TARGET e2e POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:e2e> ${CMAKE_BINARY_DIR}/victory-amd.exe)
set(E2E_ARGS $<TARGET_FILE:vicemenu> $<TARGET_FILE:fake_hook> ${HOOK}/bin/ViceHook.dll ${CMAKE_SOURCE_DIR}/data/VIceMenu)
add_test(NAME e2e COMMAND e2e ${E2E_ARGS} F4 ${CMAKE_BINARY_DIR}/e2e.png)
add_test(NAME e2e_victory_bogdy COMMAND ${CMAKE_BINARY_DIR}/victory-amd.exe ${E2E_ARGS} F2)
