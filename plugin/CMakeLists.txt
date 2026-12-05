# VST3 instrument of the ASR-10 emulator.
#
#   cmake -S plugin -B build-vst -DCMAKE_BUILD_TYPE=Release [-DVST3_SDK_ROOT=...] [-DSDL2_SOURCE_DIR=...]
#   cmake --build build-vst --config Release
#
# The VST3 SDK (MIT licence since 3.8) and SDL2 are downloaded automatically when no local
# copy is given. SDL2 is linked statically: it only draws the front panel off screen.
cmake_minimum_required(VERSION 3.25)

set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(VSTGUI_STANDALONE OFF CACHE BOOL "" FORCE)
set(VSTGUI_STANDALONE_EXAMPLES OFF CACHE BOOL "" FORCE)
set(VSTGUI_TOOLS OFF CACHE BOOL "" FORCE)
set(VSTGUI_DISABLE_UNITTESTS ON CACHE BOOL "" FORCE)
option(ASR10_VST_GUI "Build the plug-in editor (needs VSTGUI)" ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)   # universal
endif()
if(APPLE AND NOT DEFINED ENV{MACOSX_DEPLOYMENT_TARGET} AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()

project(asr10vst VERSION 0.1.0 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJC)
  enable_language(OBJCXX)   # VST3 SDK + SDL use .m/.mm sources
  # new Apple SDKs deprecate std::wstring_convert, which VSTGUI uses (built with -Werror)
  add_compile_options(-Wno-error=deprecated-declarations -Wno-deprecated-declarations)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
include(FetchContent)

# ---------------------------------------------------------------- VST3 SDK
set(VST3_SDK_ROOT "" CACHE PATH "Local copy of the VST3 SDK (empty = download)")
if(NOT ASR10_VST_GUI)
  set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
endif()
if(VST3_SDK_ROOT STREQUAL "")
  FetchContent_Declare(vst3sdk
    GIT_REPOSITORY https://github.com/steinbergmedia/vst3sdk.git
    GIT_TAG v3.8.0_build_66
    GIT_SHALLOW TRUE
    GIT_SUBMODULES base cmake pluginterfaces public.sdk vstgui4)
  FetchContent_MakeAvailable(vst3sdk)
else()
  set(vst3sdk_SOURCE_DIR ${VST3_SDK_ROOT})
  add_subdirectory(${vst3sdk_SOURCE_DIR} ${PROJECT_BINARY_DIR}/vst3sdk)
endif()
set(SMTG_VSTGUI_ROOT "${vst3sdk_SOURCE_DIR}")
smtg_enable_vst3_sdk()

# ---------------------------------------------------------------- SDL2 (static, off-screen drawing)
if(ASR10_VST_GUI)
  set(SDL2_SOURCE_DIR "" CACHE PATH "Local SDL2 source tree (empty = download)")
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_STATIC_PIC ON CACHE BOOL "" FORCE)
  set(SDL_TEST OFF CACHE BOOL "" FORCE)
  set(SDL2_DISABLE_SDL2MAIN ON CACHE BOOL "" FORCE)
  set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
  foreach(o SDL_AUDIO SDL_JOYSTICK SDL_HAPTIC SDL_HIDAPI SDL_SENSOR SDL_POWER SDL_OPENGL SDL_OPENGLES SDL_VULKAN)
    set(${o} OFF CACHE BOOL "" FORCE)
  endforeach()
  if(NOT APPLE)   # on macOS the Metal render driver needs the Metal view code: keep SDL's default
    set(SDL_METAL OFF CACHE BOOL "" FORCE)
  endif()
  if(SDL2_SOURCE_DIR STREQUAL "")
    FetchContent_Declare(sdl2 URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.12/SDL2-2.30.12.tar.gz)
    FetchContent_MakeAvailable(sdl2)
  else()
    add_subdirectory(${SDL2_SOURCE_DIR} ${PROJECT_BINARY_DIR}/sdl2 EXCLUDE_FROM_ALL)
  endif()
endif()

# ---------------------------------------------------------------- emulator core
set(EMU ${CMAKE_CURRENT_SOURCE_DIR}/..)
add_library(asr10core_pic STATIC
  ${EMU}/musashi/m68kcpu.c ${EMU}/musashi/m68kops.c ${EMU}/musashi/m68kdasm.c ${EMU}/musashi/softfloat/softfloat.c
  ${EMU}/src/asr10.cpp ${EMU}/src/dac_out.cpp ${EMU}/src/m68302.cpp ${EMU}/src/duart.cpp ${EMU}/src/fdc.cpp
  ${EMU}/src/es5506.cpp ${EMU}/src/es5510.cpp ${EMU}/src/panel.cpp ${EMU}/src/scsi.cpp ${EMU}/src/efe_disk.cpp ${EMU}/src/settings.cpp)
target_include_directories(asr10core_pic PUBLIC ${EMU}/src ${EMU}/musashi ${EMU}/musashi/softfloat)
set_target_properties(asr10core_pic PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---------------------------------------------------------------- the plug-in
set(target ASR10)
set(sources
  source/asr10_plugin.cpp source/asr10_plugin.h
  source/asr10_engine.cpp source/asr10_engine.h
  source/version.h
  ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp)
if(ASR10_VST_GUI)
  list(APPEND sources source/asr10_editor.cpp source/asr10_editor.h
       ${EMU}/src/rack_offscreen.cpp ${EMU}/src/rack_ui.cpp ${EMU}/src/vfd.cpp ${EMU}/src/lcd.cpp)
endif()

smtg_add_vst3plugin(${target} ${sources})
target_include_directories(${target} PRIVATE source ${EMU}/src)
target_link_libraries(${target} PRIVATE sdk asr10core_pic)
if(ASR10_VST_GUI)
  target_compile_definitions(${target} PRIVATE ASR10_WITH_GUI=1)
  target_link_libraries(${target} PRIVATE vstgui_support SDL2::SDL2-static)
endif()
if(UNIX AND NOT APPLE)
  target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
endif()
if(APPLE AND ASR10_VST_GUI)
  # frameworks that the static SDL2 (Cocoa video driver) pulls in
  target_link_libraries(${target} PRIVATE "-framework IOKit" "-framework Cocoa" "-framework CoreVideo" "-framework CoreGraphics" "-framework Metal" "-framework QuartzCore" "-framework CoreFoundation" "-framework Carbon" "-framework ForceFeedback" "-framework AudioToolbox" "-framework CoreAudio")
endif()
if(MINGW)
  # MSVC links these through #pragma comment(lib); MinGW needs them spelled out
  target_link_libraries(${target} PRIVATE d2d1 dwrite dwmapi shlwapi opengl32 windowscodecs
    ole32 oleaut32 uuid comdlg32 shell32 imm32 version winmm setupapi gdi32 user32)
  target_link_options(${target} PRIVATE -static)
endif()

# ROMs and the OS disk inside the bundle (Contents/Resources/roms)
file(GLOB rom_files ${EMU}/roms/*.bin ${EMU}/roms/*.img)
if(rom_files)
  smtg_target_add_plugin_resources(${target} RESOURCES ${rom_files} OUTPUT_SUBDIRECTORY roms)
else()
  message(STATUS "roms/ is empty: the plug-in will look for the ROMs in the user folder (.../Ensoniq/ASR10emu/roms)")
endif()

if(SMTG_MAC)
  smtg_target_set_bundle(${target}
    BUNDLE_IDENTIFIER "org.asr10emu.vst3"
    COMPANY_NAME "ASR10emu")
endif()

# ---------------------------------------------------------------- mapped ROM-10 effect VST3
# This is a separate audio effect plug-in. Factory package assets remain
# external/private; the bundle contains only a local path to the validated set.
set(ROM10_FACTORY_ASSET_ROOT "" CACHE STRING
    "Local private directory containing provider-index.tsv and validated ROM-10 assets")
set(rom10_target TrollfxASR10ChorRevDdlV05)
set(rom10_sources
  source/rom10_effect_plugin.cpp
  ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
  ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
  ${EMU}/src/factory_program_controller.cpp
  ${EMU}/src/es5510_factory_runtime.cpp)
smtg_add_vst3plugin(${rom10_target} ${rom10_sources})
target_include_directories(${rom10_target} PRIVATE
  source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src)
target_link_libraries(${rom10_target} PRIVATE sdk asr10core_pic)
smtg_target_add_plugin_resources(${rom10_target}
  RESOURCES "${CMAKE_CURRENT_SOURCE_DIR}/rom10-routing.txt")
if(UNIX AND NOT APPLE)
  target_link_libraries(${rom10_target} PRIVATE ${CMAKE_DL_LIBS})
endif()
if(MINGW)
  target_link_libraries(${rom10_target} PRIVATE ole32 oleaut32 uuid shell32 version)
  target_link_options(${rom10_target} PRIVATE -static)
endif()
if(SMTG_MAC)
  smtg_target_set_bundle(${rom10_target}
    BUNDLE_IDENTIFIER "audio.trollfx.asr10.chorrevddl.v05.vst3"
    COMPANY_NAME "TROLLfx")
endif()
if(ROM10_FACTORY_ASSET_ROOT STREQUAL "")
  message(STATUS "ROM-10 effect bundle will look for factory assets in its local FactoryAssets directory")
else()
  set(rom10_asset_config "${PROJECT_BINARY_DIR}/factory-assets-path.txt")
  file(WRITE "${rom10_asset_config}" "${ROM10_FACTORY_ASSET_ROOT}\n")
  smtg_target_add_plugin_resources(${rom10_target} RESOURCES "${rom10_asset_config}")
endif()

# ---------------------------------------------------------------- offline test host (optional)
option(ASR10_VST_TESTHOST "Build the minimal offline test host" OFF)
if(ASR10_VST_TESTHOST)
  add_executable(minihost test/minihost.cpp ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/hosting/module_linux.cpp)
  target_link_libraries(minihost PRIVATE sdk_hosting ${CMAKE_DL_LIBS})
endif()


# ---------------------------------------------------------------- ROM-35 program-only Windows listening candidate
# Opt-in target; leaves ROM-10 and all approved effects untouched.
option(ASR10_ROM35_PC "Build ROM-35 original-program listening candidate" OFF)
set(ROM35_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated factory assets containing provider-index.tsv")
set(ROM35_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by the Windows host; defaults to the build asset root")
if(ASR10_ROM35_PC)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${ROM35_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set ROM35_FACTORY_ASSET_ROOT to the local validated assets directory")
  endif()
  set(rom35_generated "${PROJECT_BINARY_DIR}/rom35-generated")
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_rom35_pc_identity.py"
    --provider-index "${ROM35_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${rom35_generated}"
    RESULT_VARIABLE rom35_gen_result)
  if(NOT rom35_gen_result EQUAL 0)
    message(FATAL_ERROR "ROM-35 private identity generation failed")
  endif()
  set(rom35_target TrollfxASR10Rom35V03)
  smtg_add_vst3plugin(${rom35_target}
    source/rom35_effect_plugin.cpp
    "${rom35_generated}/FactoryProgramIdentity.cpp"
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
    ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
    ${EMU}/src/factory_program_controller.cpp
    ${EMU}/src/es5510_factory_runtime.cpp)
  target_include_directories(${rom35_target} PRIVATE
    source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${rom35_generated}")
  target_link_libraries(${rom35_target} PRIVATE sdk asr10core_pic)
  if(UNIX AND NOT APPLE)
    target_link_libraries(${rom35_target} PRIVATE ${CMAKE_DL_LIBS})
  endif()
  if(MINGW)
    target_link_libraries(${rom35_target} PRIVATE ole32 oleaut32 uuid shell32 version)
    target_link_options(${rom35_target} PRIVATE -static)
  endif()
  if(SMTG_MAC)
    smtg_target_set_bundle(${rom35_target}
      BUNDLE_IDENTIFIER "audio.trollfx.asr10.rom35.v03.vst3"
      COMPANY_NAME "TROLLfx")
  endif()
  if(ROM35_RUNTIME_ASSET_ROOT STREQUAL "")
    set(ROM35_RUNTIME_ASSET_ROOT "${ROM35_FACTORY_ASSET_ROOT}")
  endif()
  file(WRITE "${rom35_generated}/factory-assets-path.txt" "${ROM35_RUNTIME_ASSET_ROOT}\n")
  smtg_target_add_plugin_resources(${rom35_target}
    RESOURCES "${rom35_generated}/factory-assets-path.txt")
endif()

# ---------------------------------------------------------------- ROM-08 Windows listening candidate
# Opt-in target; leaves ROM-10 and all approved effects untouched.
option(ASR10_ROM08_PC "Build ROM-08 original-program listening candidate" OFF)
set(ROM08_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated factory assets containing provider-index.tsv")
set(ROM08_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by the Windows host; defaults to the build asset root")
if(ASR10_ROM08_PC)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${ROM08_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set ROM08_FACTORY_ASSET_ROOT to the local validated assets directory")
  endif()
  set(rom08_generated "${PROJECT_BINARY_DIR}/rom08-generated")
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_rom08_pc_identity.py"
    --provider-index "${ROM08_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${rom08_generated}"
    RESULT_VARIABLE rom08_gen_result)
  if(NOT rom08_gen_result EQUAL 0)
    message(FATAL_ERROR "ROM-08 private identity generation failed")
  endif()
  set(rom08_target TrollfxASR10Rom08V01)
  smtg_add_vst3plugin(${rom08_target}
    source/rom08_effect_plugin.cpp
    "${rom08_generated}/FactoryProgramIdentity.cpp"
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
    ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
    ${EMU}/src/factory_program_controller.cpp
    ${EMU}/src/es5510_factory_runtime.cpp)
  target_include_directories(${rom08_target} PRIVATE
    source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${rom08_generated}")
  target_link_libraries(${rom08_target} PRIVATE sdk asr10core_pic)
  if(UNIX AND NOT APPLE)
    target_link_libraries(${rom08_target} PRIVATE ${CMAKE_DL_LIBS})
  endif()
  if(MINGW)
    target_link_libraries(${rom08_target} PRIVATE ole32 oleaut32 uuid shell32 version)
    target_link_options(${rom08_target} PRIVATE -static)
  endif()
  if(SMTG_MAC)
    smtg_target_set_bundle(${rom08_target}
      BUNDLE_IDENTIFIER "audio.trollfx.asr10.rom08.v01.vst3"
      COMPANY_NAME "TROLLfx")
  endif()
  if(ROM08_RUNTIME_ASSET_ROOT STREQUAL "")
    set(ROM08_RUNTIME_ASSET_ROOT "${ROM08_FACTORY_ASSET_ROOT}")
  endif()
  file(WRITE "${rom08_generated}/factory-assets-path.txt" "${ROM08_RUNTIME_ASSET_ROOT}\n")
  smtg_target_add_plugin_resources(${rom08_target}
    RESOURCES "${rom08_generated}/factory-assets-path.txt")
endif()

# ---------------------------------------------------------------- ROM-07 Windows listening candidate
# Opt-in target; leaves ROM-10 and all approved effects untouched.
option(ASR10_ROM07_PC "Build ROM-07 original-program listening candidate" OFF)
set(ROM07_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated factory assets containing provider-index.tsv")
set(ROM07_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by the Windows host; defaults to the build asset root")
if(ASR10_ROM07_PC)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${ROM07_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set ROM07_FACTORY_ASSET_ROOT to the local validated assets directory")
  endif()
  set(rom07_generated "${PROJECT_BINARY_DIR}/rom07-generated")
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_rom07_pc_identity.py"
    --provider-index "${ROM07_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${rom07_generated}"
    RESULT_VARIABLE rom07_gen_result)
  if(NOT rom07_gen_result EQUAL 0)
    message(FATAL_ERROR "ROM-07 private identity generation failed")
  endif()
  set(rom07_target TrollfxASR10Rom07V01)
  smtg_add_vst3plugin(${rom07_target}
    source/rom07_effect_plugin.cpp
    "${rom07_generated}/FactoryProgramIdentity.cpp"
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
    ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
    ${EMU}/src/factory_program_controller.cpp
    ${EMU}/src/es5510_factory_runtime.cpp)
  target_include_directories(${rom07_target} PRIVATE
    source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${rom07_generated}")
  target_link_libraries(${rom07_target} PRIVATE sdk asr10core_pic)
  if(UNIX AND NOT APPLE)
    target_link_libraries(${rom07_target} PRIVATE ${CMAKE_DL_LIBS})
  endif()
  if(MINGW)
    target_link_libraries(${rom07_target} PRIVATE ole32 oleaut32 uuid shell32 version)
    target_link_options(${rom07_target} PRIVATE -static)
  endif()
  if(SMTG_MAC)
    smtg_target_set_bundle(${rom07_target}
      BUNDLE_IDENTIFIER "audio.trollfx.asr10.rom07.v01.vst3"
      COMPANY_NAME "TROLLfx")
  endif()
  if(ROM07_RUNTIME_ASSET_ROOT STREQUAL "")
    set(ROM07_RUNTIME_ASSET_ROOT "${ROM07_FACTORY_ASSET_ROOT}")
  endif()
  file(WRITE "${rom07_generated}/factory-assets-path.txt" "${ROM07_RUNTIME_ASSET_ROOT}\n")
  smtg_target_add_plugin_resources(${rom07_target}
    RESOURCES "${rom07_generated}/factory-assets-path.txt")
endif()

# ---------------------------------------------------------------- ROM-42 Windows listening candidate
# Opt-in target; leaves ROM-10 and all approved effects untouched.
option(ASR10_ROM42_PC "Build ROM-42 original-program listening candidate" OFF)
set(ROM42_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated factory assets containing provider-index.tsv")
set(ROM42_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by the Windows host; defaults to the build asset root")
if(ASR10_ROM42_PC)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${ROM42_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set ROM42_FACTORY_ASSET_ROOT to the local validated assets directory")
  endif()
  set(rom42_generated "${PROJECT_BINARY_DIR}/rom42-generated")
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_rom42_pc_identity.py"
    --provider-index "${ROM42_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${rom42_generated}"
    RESULT_VARIABLE rom42_gen_result)
  if(NOT rom42_gen_result EQUAL 0)
    message(FATAL_ERROR "ROM-42 private identity generation failed")
  endif()
  set(rom42_target TrollfxASR10Rom42V01)
  smtg_add_vst3plugin(${rom42_target}
    source/rom42_effect_plugin.cpp
    "${rom42_generated}/FactoryProgramIdentity.cpp"
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
    ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
    ${EMU}/src/factory_program_controller.cpp
    ${EMU}/src/es5510_factory_runtime.cpp)
  target_include_directories(${rom42_target} PRIVATE
    source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${rom42_generated}")
  target_link_libraries(${rom42_target} PRIVATE sdk asr10core_pic)
  if(UNIX AND NOT APPLE)
    target_link_libraries(${rom42_target} PRIVATE ${CMAKE_DL_LIBS})
  endif()
  if(MINGW)
    target_link_libraries(${rom42_target} PRIVATE ole32 oleaut32 uuid shell32 version)
    target_link_options(${rom42_target} PRIVATE -static)
  endif()
  if(SMTG_MAC)
    smtg_target_set_bundle(${rom42_target}
      BUNDLE_IDENTIFIER "audio.trollfx.asr10.rom42.v01.vst3"
      COMPANY_NAME "TROLLfx")
  endif()
  if(ROM42_RUNTIME_ASSET_ROOT STREQUAL "")
    set(ROM42_RUNTIME_ASSET_ROOT "${ROM42_FACTORY_ASSET_ROOT}")
  endif()
  file(WRITE "${rom42_generated}/factory-assets-path.txt" "${ROM42_RUNTIME_ASSET_ROOT}\n")
  smtg_target_add_plugin_resources(${rom42_target}
    RESOURCES "${rom42_generated}/factory-assets-path.txt")
endif()

# ---------------------------------------------------------------- Batch 01 Windows listening previews
option(ASR10_PC_BATCH01 "Build five original-program PC listening candidates" OFF)
set(BATCH01_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(BATCH01_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_BATCH01)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${BATCH01_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set BATCH01_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(BATCH01_RUNTIME_ASSET_ROOT STREQUAL "")
    set(BATCH01_RUNTIME_ASSET_ROOT "${BATCH01_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 33 34 36 06 25)
    set(gen_dir "${PROJECT_BINARY_DIR}/batch01-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_batch01_identity.py"
      --slot "${slot}" --provider-index "${BATCH01_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    if(slot STREQUAL "25")
      set(target TrollfxASR10Rom25V03)
    else()
      set(target TrollfxASR10Rom${slot}V01)
    endif()
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.batch01.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${BATCH01_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND batch01_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCBatch01 DEPENDS ${batch01_targets})
endif()

# ---------------------------------------------------------------- Batch 02 Windows listening previews
option(ASR10_PC_BATCH02 "Build five original-program PC listening candidates" OFF)
set(BATCH02_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(BATCH02_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_BATCH02)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${BATCH02_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set BATCH02_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(BATCH02_RUNTIME_ASSET_ROOT STREQUAL "")
    set(BATCH02_RUNTIME_ASSET_ROOT "${BATCH02_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 14 15 16 18 19)
    set(gen_dir "${PROJECT_BINARY_DIR}/batch02-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_batch02_identity.py"
      --slot "${slot}" --provider-index "${BATCH02_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10Rom${slot}V01)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.batch02.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${BATCH02_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND batch02_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCBatch02 DEPENDS ${batch02_targets})
endif()

# ---------------------------------------------------------------- Batch 03 Windows listening previews
option(ASR10_PC_BATCH03 "Build five original-program PC listening candidates" OFF)
set(BATCH03_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(BATCH03_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_BATCH03)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${BATCH03_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set BATCH03_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(BATCH03_RUNTIME_ASSET_ROOT STREQUAL "")
    set(BATCH03_RUNTIME_ASSET_ROOT "${BATCH03_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 20 21 22 23 24)
    set(gen_dir "${PROJECT_BINARY_DIR}/batch03-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_batch03_identity.py"
      --slot "${slot}" --provider-index "${BATCH03_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10Rom${slot}V01)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.batch03.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${BATCH03_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND batch03_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCBatch03 DEPENDS ${batch03_targets})
endif()

# ---------------------------------------------------------------- Batch 04 Windows listening previews
option(ASR10_PC_BATCH04 "Build ten original-program PC listening candidates" OFF)
set(BATCH04_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(BATCH04_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_BATCH04)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${BATCH04_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set BATCH04_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(BATCH04_RUNTIME_ASSET_ROOT STREQUAL "")
    set(BATCH04_RUNTIME_ASSET_ROOT "${BATCH04_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 28 29 30 43 44 45 46 47 48 49)
    set(gen_dir "${PROJECT_BINARY_DIR}/batch04-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_batch04_identity.py"
      --slot "${slot}" --provider-index "${BATCH04_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10Rom${slot}V01)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_compile_definitions(${target} PRIVATE TROLLFX_PC_BATCH04=1)
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.batch04.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${BATCH04_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND batch04_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCBatch04 DEPENDS ${batch04_targets})
endif()

# ---------------------------------------------------------------- Batch 05 Windows listening previews
option(ASR10_PC_BATCH05 "Build seven original-program PC listening candidates" OFF)
set(BATCH05_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(BATCH05_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_BATCH05)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${BATCH05_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set BATCH05_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(BATCH05_RUNTIME_ASSET_ROOT STREQUAL "")
    set(BATCH05_RUNTIME_ASSET_ROOT "${BATCH05_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 09 26 37 38 39 40 41)
    set(gen_dir "${PROJECT_BINARY_DIR}/batch05-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_batch05_identity.py"
      --slot "${slot}" --provider-index "${BATCH05_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10Rom${slot}V01)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.batch05.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${BATCH05_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND batch05_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCBatch05 DEPENDS ${batch05_targets})
endif()

# ---------------------------------------------------------------- Batch 06 final Windows listening previews
option(ASR10_PC_BATCH06 "Build thirteen original-program PC listening candidates" OFF)
set(BATCH06_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(BATCH06_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_BATCH06)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${BATCH06_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set BATCH06_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(BATCH06_RUNTIME_ASSET_ROOT STREQUAL "")
    set(BATCH06_RUNTIME_ASSET_ROOT "${BATCH06_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 01 02 03 04 05 11 12 13 17 27 31 32 50)
    set(gen_dir "${PROJECT_BINARY_DIR}/batch06-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_batch06_identity.py"
      --slot "${slot}" --provider-index "${BATCH06_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10Rom${slot}V01)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_compile_definitions(${target} PRIVATE TROLLFX_PC_BATCH06=1)
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.batch06.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${BATCH06_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND batch06_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCBatch06 DEPENDS ${batch06_targets})
endif()

# ---------------------------------------------------------------- Targeted V0.2 revision candidates
option(ASR10_PC_REVISION01 "Build four isolated post-batch revision candidates" OFF)
set(REVISION01_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(REVISION01_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_REVISION01)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${REVISION01_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set REVISION01_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(REVISION01_RUNTIME_ASSET_ROOT STREQUAL "")
    set(REVISION01_RUNTIME_ASSET_ROOT "${REVISION01_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 23 39 40 41)
    set(gen_dir "${PROJECT_BINARY_DIR}/revision01-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_revision01_identity.py"
      --slot "${slot}" --provider-index "${REVISION01_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10Rom${slot}V02)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.revision01.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${REVISION01_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND revision01_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCRevision01 DEPENDS ${revision01_targets})
endif()

# ---------------------------------------------------------------- Filter completion V0.2 listening candidates
option(ASR10_PC_FILTER_REVISION "Build four filter-completion V0.2 candidates" OFF)
set(FILTER_REVISION_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(FILTER_REVISION_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_FILTER_REVISION)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${FILTER_REVISION_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set FILTER_REVISION_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(FILTER_REVISION_RUNTIME_ASSET_ROOT STREQUAL "")
    set(FILTER_REVISION_RUNTIME_ASSET_ROOT "${FILTER_REVISION_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 28 29 30 47)
    set(gen_dir "${PROJECT_BINARY_DIR}/filter-revision-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_filter_revision_identity.py"
      --slot "${slot}" --provider-index "${FILTER_REVISION_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10Rom${slot}V02)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_compile_definitions(${target} PRIVATE TROLLFX_PC_BATCH04=1)
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.filterrevision.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${FILTER_REVISION_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND filter_revision_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCFilterRevision DEPENDS ${filter_revision_targets})
endif()

# ---------------------------------------------------------------- Guitar V0.3 direct-record refinement
option(ASR10_PC_GUITAR_V03 "Build three guitar direct-record V0.3 candidates" OFF)
set(GUITAR_V03_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(GUITAR_V03_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_GUITAR_V03)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${GUITAR_V03_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set GUITAR_V03_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(GUITAR_V03_RUNTIME_ASSET_ROOT STREQUAL "")
    set(GUITAR_V03_RUNTIME_ASSET_ROOT "${GUITAR_V03_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 28 29 30)
    set(gen_dir "${PROJECT_BINARY_DIR}/guitar-v03-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_guitar_v03_identity.py"
      --slot "${slot}" --provider-index "${GUITAR_V03_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10Rom${slot}V03)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_compile_definitions(${target} PRIVATE TROLLFX_PC_BATCH04=1)
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.guitarv03.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${GUITAR_V03_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND guitar_v03_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCGuitarV03 DEPENDS ${guitar_v03_targets})
endif()

# ---------------------------------------------------------------- Original EQ table refinements
option(ASR10_ROM35_TABLE_REVISION "Build ROM-35 original-program listening candidate" OFF)
set(TABLE_REVISION_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated factory assets containing provider-index.tsv")
set(TABLE_REVISION_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by the Windows host; defaults to the build asset root")
if(ASR10_ROM35_TABLE_REVISION)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${TABLE_REVISION_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set TABLE_REVISION_FACTORY_ASSET_ROOT to the local validated assets directory")
  endif()
  set(rom35_table_generated "${PROJECT_BINARY_DIR}/rom35-table-generated")
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_rom35_pc_identity.py"
    --provider-index "${TABLE_REVISION_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${rom35_table_generated}"
    RESULT_VARIABLE rom35_table_gen_result)
  if(NOT rom35_table_gen_result EQUAL 0)
    message(FATAL_ERROR "ROM-35 private identity generation failed")
  endif()
  set(rom35_table_target TrollfxASR10Rom35V04)
  smtg_add_vst3plugin(${rom35_table_target}
    source/rom35_effect_plugin.cpp
    "${rom35_table_generated}/FactoryProgramIdentity.cpp"
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
    ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
    ${EMU}/src/factory_program_controller.cpp
    ${EMU}/src/es5510_factory_runtime.cpp)
  target_include_directories(${rom35_table_target} PRIVATE
    source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${rom35_table_generated}")
  target_compile_definitions(${rom35_table_target} PRIVATE TROLLFX_ROM35_TABLE_REVISION=1)
  target_link_libraries(${rom35_table_target} PRIVATE sdk asr10core_pic)
  if(UNIX AND NOT APPLE)
    target_link_libraries(${rom35_table_target} PRIVATE ${CMAKE_DL_LIBS})
  endif()
  if(MINGW)
    target_link_libraries(${rom35_table_target} PRIVATE ole32 oleaut32 uuid shell32 version)
    target_link_options(${rom35_table_target} PRIVATE -static)
  endif()
  if(SMTG_MAC)
    smtg_target_set_bundle(${rom35_table_target}
      BUNDLE_IDENTIFIER "audio.trollfx.asr10.rom35.v04.vst3"
      COMPANY_NAME "TROLLfx")
  endif()
  if(TABLE_REVISION_RUNTIME_ASSET_ROOT STREQUAL "")
    set(TABLE_REVISION_RUNTIME_ASSET_ROOT "${TABLE_REVISION_FACTORY_ASSET_ROOT}")
  endif()
  file(WRITE "${rom35_table_generated}/factory-assets-path.txt" "${TABLE_REVISION_RUNTIME_ASSET_ROOT}\n")
  smtg_target_add_plugin_resources(${rom35_table_target}
    RESOURCES "${rom35_table_generated}/factory-assets-path.txt")
endif()
option(ASR10_ROM42_TABLE_REVISION "Build ROM-42 original-program listening candidate" OFF)
set(TABLE_REVISION_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated factory assets containing provider-index.tsv")
set(TABLE_REVISION_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by the Windows host; defaults to the build asset root")
if(ASR10_ROM42_TABLE_REVISION)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${TABLE_REVISION_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set TABLE_REVISION_FACTORY_ASSET_ROOT to the local validated assets directory")
  endif()
  set(rom42_table_generated "${PROJECT_BINARY_DIR}/rom42-table-generated")
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_rom42_pc_identity.py"
    --provider-index "${TABLE_REVISION_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${rom42_table_generated}"
    RESULT_VARIABLE rom42_table_gen_result)
  if(NOT rom42_table_gen_result EQUAL 0)
    message(FATAL_ERROR "ROM-42 private identity generation failed")
  endif()
  set(rom42_table_target TrollfxASR10Rom42V02)
  smtg_add_vst3plugin(${rom42_table_target}
    source/rom42_effect_plugin.cpp
    "${rom42_table_generated}/FactoryProgramIdentity.cpp"
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
    ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
    ${EMU}/src/factory_program_controller.cpp
    ${EMU}/src/es5510_factory_runtime.cpp)
  target_include_directories(${rom42_table_target} PRIVATE
    source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${rom42_table_generated}")
  target_compile_definitions(${rom42_table_target} PRIVATE TROLLFX_ROM42_TABLE_REVISION=1)
  target_link_libraries(${rom42_table_target} PRIVATE sdk asr10core_pic)
  if(UNIX AND NOT APPLE)
    target_link_libraries(${rom42_table_target} PRIVATE ${CMAKE_DL_LIBS})
  endif()
  if(MINGW)
    target_link_libraries(${rom42_table_target} PRIVATE ole32 oleaut32 uuid shell32 version)
    target_link_options(${rom42_table_target} PRIVATE -static)
  endif()
  if(SMTG_MAC)
    smtg_target_set_bundle(${rom42_table_target}
      BUNDLE_IDENTIFIER "audio.trollfx.asr10.rom42.v02.vst3"
      COMPANY_NAME "TROLLfx")
  endif()
  if(TABLE_REVISION_RUNTIME_ASSET_ROOT STREQUAL "")
    set(TABLE_REVISION_RUNTIME_ASSET_ROOT "${TABLE_REVISION_FACTORY_ASSET_ROOT}")
  endif()
  file(WRITE "${rom42_table_generated}/factory-assets-path.txt" "${TABLE_REVISION_RUNTIME_ASSET_ROOT}\n")
  smtg_target_add_plugin_resources(${rom42_table_target}
    RESOURCES "${rom42_table_generated}/factory-assets-path.txt")
endif()

# ---------------------------------------------------------------- FX Unit 50-effect editor collection
option(ASR10_PC_FX_UNIT_50 "Build the consolidated FX Unit switching pilot" OFF)
set(FX_UNIT_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(FX_UNIT_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_FX_UNIT_50)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  find_package(Threads REQUIRED)
  if(NOT EXISTS "${FX_UNIT_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set FX_UNIT_FACTORY_ASSET_ROOT to the validated asset directory")
  endif()
  if(FX_UNIT_RUNTIME_ASSET_ROOT STREQUAL "")
    set(FX_UNIT_RUNTIME_ASSET_ROOT "${FX_UNIT_FACTORY_ASSET_ROOT}")
  endif()
  set(fx_unit_gen "${PROJECT_BINARY_DIR}/fx-unit-pilot-generated")
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_fx_unit_collection_identity.py"
    --provider-index "${FX_UNIT_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${fx_unit_gen}"
    RESULT_VARIABLE fx_unit_gen_result)
  if(NOT fx_unit_gen_result EQUAL 0)
    message(FATAL_ERROR "FX Unit pilot identity generation failed")
  endif()
  set(fx_unit_target TrollfxASR10FXUnit50V101)
  # Keep the shared project version unchanged for other packages, while the
  # ARR-50 V0.3 module metadata matches this target's plugin class version.
  set(_fx_unit_project_version_before_arr50 "${PROJECT_VERSION}")
  set(PROJECT_VERSION 0.5.0)
  smtg_add_vst3plugin(${fx_unit_target} PACKAGE_NAME TrollfxASR10ARR50V05 SOURCES_LIST
    source/fx_unit_pilot.cpp
    ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
    ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
    ${EMU}/src/factory_program_controller.cpp
    ${EMU}/src/es5510_factory_runtime.cpp)
  set(PROJECT_VERSION "${_fx_unit_project_version_before_arr50}")
  unset(_fx_unit_project_version_before_arr50)
  target_include_directories(${fx_unit_target} PRIVATE source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${fx_unit_gen}")
  target_compile_features(${fx_unit_target} PRIVATE cxx_std_17)
  target_link_libraries(${fx_unit_target} PRIVATE sdk asr10core_pic Threads::Threads)
  if(WIN32)
    target_link_libraries(${fx_unit_target} PRIVATE user32 gdi32)
  endif()
  if(UNIX AND NOT APPLE)
    target_link_libraries(${fx_unit_target} PRIVATE ${CMAKE_DL_LIBS})
  endif()
  if(MINGW)
    target_link_libraries(${fx_unit_target} PRIVATE ole32 oleaut32 uuid shell32 version)
    target_link_options(${fx_unit_target} PRIVATE -static)
  endif()
  if(SMTG_MAC)
    smtg_target_set_bundle(${fx_unit_target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.arr50.v05" COMPANY_NAME "TROLLfx")
  endif()
  file(WRITE "${fx_unit_gen}/factory-assets-path.txt" "${FX_UNIT_RUNTIME_ASSET_ROOT}\n")
  smtg_target_add_plugin_resources(${fx_unit_target} RESOURCES "${fx_unit_gen}/factory-assets-path.txt")
  add_executable(TrollfxFXUnitRegistryCheck EXCLUDE_FROM_ALL ${EMU}/tests/test_fx_unit_registry.cpp)
  target_include_directories(TrollfxFXUnitRegistryCheck PRIVATE ${EMU}/include ${EMU}/src)
  target_compile_features(TrollfxFXUnitRegistryCheck PRIVATE cxx_std_17)
  add_executable(TrollfxFXUnitSwitchCheck EXCLUDE_FROM_ALL ${EMU}/tests/test_fx_unit_switch.cpp)
  target_include_directories(TrollfxFXUnitSwitchCheck PRIVATE ${EMU}/include)
  target_compile_features(TrollfxFXUnitSwitchCheck PRIVATE cxx_std_17)
  target_link_libraries(TrollfxFXUnitSwitchCheck PRIVATE Threads::Threads)
  add_executable(TrollfxFXUnitEditorCheck EXCLUDE_FROM_ALL ${EMU}/tests/test_fx_unit_editor_model.cpp)
  target_include_directories(TrollfxFXUnitEditorCheck PRIVATE ${EMU}/include ${EMU}/src)
  target_compile_features(TrollfxFXUnitEditorCheck PRIVATE cxx_std_17)
endif()

# ---------------------------------------------------------------- Original guitar table and detector filter refinements
option(ASR10_PC_FINAL_FILTER "Build nine guitar and detector filter revisions" OFF)
set(FINAL_FILTER_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(FINAL_FILTER_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_FINAL_FILTER)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${FINAL_FILTER_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set FINAL_FILTER_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(FINAL_FILTER_RUNTIME_ASSET_ROOT STREQUAL "")
    set(FINAL_FILTER_RUNTIME_ASSET_ROOT "${FINAL_FILTER_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 28 29 30 43 44 46 47 48 50)
    set(gen_dir "${PROJECT_BINARY_DIR}/final-filter-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_final_filter_identity.py"
      --slot "${slot}" --provider-index "${FINAL_FILTER_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    if(slot LESS 31)
      set(target TrollfxASR10Rom${slot}V04)
    else()
      set(target TrollfxASR10Rom${slot}V03)
    endif()
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_compile_definitions(${target} PRIVATE TROLLFX_PC_BATCH04=1 TROLLFX_PC_FINAL_FILTER=1)
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.finalfilter.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${FINAL_FILTER_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND final_filter_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCFinalFilter DEPENDS ${final_filter_targets})
endif()

# ---------------------------------------------------------------- Experimental ten-effect listening batch
option(ASR10_PC_EXPERIMENTAL10 "Build ten original-program PC listening candidates" OFF)
set(EXPERIMENTAL10_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(EXPERIMENTAL10_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_EXPERIMENTAL10)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${EXPERIMENTAL10_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set EXPERIMENTAL10_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(EXPERIMENTAL10_RUNTIME_ASSET_ROOT STREQUAL "")
    set(EXPERIMENTAL10_RUNTIME_ASSET_ROOT "${EXPERIMENTAL10_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 01 07 08 09 26 35 37 38 39 40)
    set(gen_dir "${PROJECT_BINARY_DIR}/experimental10-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_experimental10_identity.py"
      --slot "${slot}" --provider-index "${EXPERIMENTAL10_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10Exp10Rom${slot}V01)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_compile_definitions(${target} PRIVATE TROLLFX_PC_EXPERIMENTAL10=1 TROLLFX_ENABLE_HALL_DECAY_COMPAT=1)
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.experimental10.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${EXPERIMENTAL10_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND experimental10_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCExperimental10 DEPENDS ${experimental10_targets})
endif()


# Dedicated AR11B standalone listening batch
option(ASR10_PC_AR11B "Build ten original-program PC listening candidates" OFF)
set(AR11B_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(AR11B_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_AR11B)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${AR11B_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set AR11B_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(AR11B_RUNTIME_ASSET_ROOT STREQUAL "")
    set(AR11B_RUNTIME_ASSET_ROOT "${AR11B_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 03 04 06 07 08 09 10 12 35 37)
    set(gen_dir "${PROJECT_BINARY_DIR}/ar11b-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_ar11b_identity.py"
      --slot "${slot}" --provider-index "${AR11B_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10AR11BRom${slot}V01)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_compile_definitions(${target} PRIVATE TROLLFX_PC_EXPERIMENTAL10=1 TROLLFX_ENABLE_HALL_DECAY_COMPAT=1)
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.ar11b.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${AR11B_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND ar11b_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCAR11B DEPENDS ${ar11b_targets})
endif()

# Dedicated AR12 standalone listening batch
option(ASR10_PC_AR12 "Build ten original-program PC listening candidates" OFF)
set(AR12_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(AR12_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_AR12)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${AR12_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set AR12_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(AR12_RUNTIME_ASSET_ROOT STREQUAL "")
    set(AR12_RUNTIME_ASSET_ROOT "${AR12_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 11 13 14 15 16 17 18 19 25 42)
    set(gen_dir "${PROJECT_BINARY_DIR}/ar12-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_ar12_identity.py"
      --slot "${slot}" --provider-index "${AR12_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10AR12Rom${slot}V01)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_compile_definitions(${target} PRIVATE TROLLFX_PC_EXPERIMENTAL10=1 TROLLFX_PC_FACTORY_SUM=1 TROLLFX_ENABLE_HALL_DECAY_COMPAT=1)
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.ar12.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${AR12_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND ar12_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCAR12 DEPENDS ${ar12_targets})
endif()

# Dedicated ROM13WAH02 standalone listening batch
option(ASR10_PC_ROM13WAH02 "Build isolated ROM13 wah listening candidate" OFF)
set(ROM13WAH02_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(ROM13WAH02_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_ROM13WAH02)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${ROM13WAH02_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set ROM13WAH02_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(ROM13WAH02_RUNTIME_ASSET_ROOT STREQUAL "")
    set(ROM13WAH02_RUNTIME_ASSET_ROOT "${ROM13WAH02_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 13)
    set(gen_dir "${PROJECT_BINARY_DIR}/rom13wah02-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_rom13_wah_v02_identity.py"
      --slot "${slot}" --provider-index "${ROM13WAH02_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(FATAL_ERROR "ROM${slot} identity generation failed")
    endif()
    set(target TrollfxASR10ROM13WAH02Rom${slot}V02)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_compile_definitions(${target} PRIVATE TROLLFX_PC_EXPERIMENTAL10=1 TROLLFX_PC_FACTORY_SUM=1 TROLLFX_ENABLE_HALL_DECAY_COMPAT=1)
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.rom13wah02.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${ROM13WAH02_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND rom13wah02_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCROM13WAH02 DEPENDS ${rom13wah02_targets})
endif()


# Dedicated ARR01 standalone listening batch
option(ASR10_PC_ARR01 "Build fifty ARR standalone listening candidates" OFF)
set(ARR01_FACTORY_ASSET_ROOT "" CACHE PATH "Private validated assets with provider-index.tsv")
set(ARR01_RUNTIME_ASSET_ROOT "" CACHE STRING "Asset directory as seen by Windows")
if(ASR10_PC_ARR01)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(NOT EXISTS "${ARR01_FACTORY_ASSET_ROOT}/provider-index.tsv")
    message(FATAL_ERROR "Set ARR01_FACTORY_ASSET_ROOT to the validated asset root")
  endif()
  if(ARR01_RUNTIME_ASSET_ROOT STREQUAL "")
    set(ARR01_RUNTIME_ASSET_ROOT "${ARR01_FACTORY_ASSET_ROOT}")
  endif()
  foreach(slot IN ITEMS 01 02 03 04 05 06 07 08 09 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32 33 34 35 36 37 38 39 40 41 42 43 44 45 46 47 48 49 50)
    set(gen_dir "${PROJECT_BINARY_DIR}/arr01-rom${slot}-generated")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${EMU}/tools/generate_pc_arr01_identity.py"
      --slot "${slot}" --provider-index "${ARR01_FACTORY_ASSET_ROOT}/provider-index.tsv" --output "${gen_dir}"
      RESULT_VARIABLE gen_result)
    if(NOT gen_result EQUAL 0)
      message(WARNING "ARR01 ROM${slot} identity generation failed; skipping this target")
      continue()
    endif()
    set(target TrollfxASR10ARR01Rom${slot}V01)
    smtg_add_vst3plugin(${target}
      source/pc_batch01_effect.cpp
      "${gen_dir}/FactoryProgramIdentity.cpp"
      ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp
      ${EMU}/force_plugin/src/FactoryPackageProvider.cpp
      ${EMU}/src/factory_program_controller.cpp
      ${EMU}/src/es5510_factory_runtime.cpp)
    target_include_directories(${target} PRIVATE
      source ${EMU}/src ${EMU}/include ${EMU}/force_plugin/src "${gen_dir}")
    target_compile_definitions(${target} PRIVATE TROLLFX_PC_EXPERIMENTAL10=1 TROLLFX_PC_FACTORY_SUM=1 TROLLFX_ENABLE_HALL_DECAY_COMPAT=1)
    target_link_libraries(${target} PRIVATE sdk asr10core_pic)
    if(UNIX AND NOT APPLE)
      target_link_libraries(${target} PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if(MINGW)
      target_link_libraries(${target} PRIVATE ole32 oleaut32 uuid shell32 version)
      target_link_options(${target} PRIVATE -static)
    endif()
    if(SMTG_MAC)
      smtg_target_set_bundle(${target} BUNDLE_IDENTIFIER "audio.trollfx.asr10.arr01.rom${slot}" COMPANY_NAME "TROLLfx")
    endif()
    file(WRITE "${gen_dir}/factory-assets-path.txt" "${ARR01_RUNTIME_ASSET_ROOT}\n")
    smtg_target_add_plugin_resources(${target} RESOURCES "${gen_dir}/factory-assets-path.txt")
    list(APPEND arr01_targets ${target})
  endforeach()
  add_custom_target(TrollfxASR10PCARR01 DEPENDS ${arr01_targets})
endif()
