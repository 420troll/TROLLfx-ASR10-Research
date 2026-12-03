cmake_minimum_required(VERSION 3.16)
project(TROLLfxES5510Core VERSION 1.0.0 LANGUAGES CXX)

option(TROLLFX_CORE_HALL_DECAY_COMPAT "Build listening-approved HALL compatibility APIs" ON)
option(TROLLFX_BUILD_PORTABLE_EXAMPLE "Compile the framework-neutral integration example" ON)
include(CTest)

find_package(Threads REQUIRED)

add_library(trollfx_es5510 STATIC
  ../src/es5510.cpp
  ../src/es5510_factory_runtime.cpp
  ../src/room_effect_controller.cpp
  ../src/small_plate_effect_controller.cpp
  ../src/factory_program_controller.cpp)
add_library(trollfx::es5510 ALIAS trollfx_es5510)
set_target_properties(trollfx_es5510 PROPERTIES EXPORT_NAME es5510 POSITION_INDEPENDENT_CODE ON)
target_compile_features(trollfx_es5510 PUBLIC cxx_std_17)
target_include_directories(trollfx_es5510
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
         $<INSTALL_INTERFACE:include>
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)
target_compile_definitions(trollfx_es5510 PUBLIC
  TROLLFX_ENABLE_ES5510_DIAGNOSTICS=0
  TROLLFX_ENABLE_HALL_DECAY_COMPAT=$<BOOL:${TROLLFX_CORE_HALL_DECAY_COMPAT}>)
target_link_libraries(trollfx_es5510 PUBLIC Threads::Threads)
if(MSVC)
  target_compile_options(trollfx_es5510 PRIVATE /W4 /permissive-)
else()
  target_compile_options(trollfx_es5510 PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TROLLFX_BUILD_PORTABLE_EXAMPLE)
  add_library(trollfx_portable_integration_example OBJECT
    ../examples/portable_engine_integration.cpp)
  target_include_directories(trollfx_portable_integration_example PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)
  target_link_libraries(trollfx_portable_integration_example PRIVATE trollfx::es5510)
endif()

if(BUILD_TESTING)
  add_executable(trollfx_portable_state_test ../tests/test_portable_parameter_state.cpp)
  target_link_libraries(trollfx_portable_state_test PRIVATE trollfx::es5510)
  add_test(NAME portable_parameter_state COMMAND trollfx_portable_state_test)
  add_executable(trollfx_portable_all50_test ../tests/test_portable_all50.cpp)
  target_link_libraries(trollfx_portable_all50_test PRIVATE trollfx::es5510)
  add_test(NAME portable_all50 COMMAND trollfx_portable_all50_test)
  add_executable(trollfx_portable_registry_test ../tests/test_fx_unit_registry.cpp)
  target_link_libraries(trollfx_portable_registry_test PRIVATE trollfx::es5510)
  add_test(NAME portable_registry COMMAND trollfx_portable_registry_test)
  add_executable(trollfx_original_cpu_background_test ../tests/test_original_cpu_background.cpp)
  target_link_libraries(trollfx_original_cpu_background_test PRIVATE trollfx::es5510)
  add_test(NAME original_cpu_background COMMAND trollfx_original_cpu_background_test)
  add_executable(trollfx_rom09_rotor_runtime_test ../tests/test_rom09_rotor_runtime.cpp)
  target_link_libraries(trollfx_rom09_rotor_runtime_test PRIVATE trollfx::es5510)
  add_test(NAME rom09_rotor_runtime COMMAND trollfx_rom09_rotor_runtime_test)
  add_custom_target(TrollfxPortableAll50 DEPENDS trollfx_rom09_rotor_runtime_test trollfx_original_cpu_background_test trollfx_portable_all50_test trollfx_portable_registry_test trollfx_portable_state_test)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
install(TARGETS trollfx_es5510 EXPORT TROLLfxES5510Targets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY ../include/trollfx DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT TROLLfxES5510Targets NAMESPACE trollfx::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/TROLLfxES5510)
configure_package_config_file(TROLLfxES5510Config.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/TROLLfxES5510Config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/TROLLfxES5510)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/TROLLfxES5510ConfigVersion.cmake
  VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/TROLLfxES5510Config.cmake
              ${CMAKE_CURRENT_BINARY_DIR}/TROLLfxES5510ConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/TROLLfxES5510)
