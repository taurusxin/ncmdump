cmake_minimum_required(VERSION 3.21)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg.json" manifest)
string(JSON default_version GET "${manifest}" version)
project(ncmdump VERSION ${default_version} LANGUAGES CXX)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg.json")
include(GNUInstallDirs)
include(CTest)

if(NOT DEFINED NCMDUMP_VERSION)
  set(NCMDUMP_VERSION "${PROJECT_VERSION}")
endif()
if(NOT NCMDUMP_VERSION MATCHES "^[0-9]+[.][0-9]+[.][0-9]+(-(alpha|beta|rc)[.][0-9]+)?$")
  message(FATAL_ERROR "Invalid NCMDUMP_VERSION")
endif()

if(MSVC)
  add_compile_options(/utf-8 /permissive-)
  if(VCPKG_TARGET_TRIPLET MATCHES "-windows-static$")
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  endif()
endif()
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(ZLIB QUIET)
find_package(TagLib 2 CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(cxxopts 3 CONFIG REQUIRED)

add_library(ncmdump_core STATIC
  src/core/converter.cpp
  src/core/reader.cpp
  src/core/metadata.cpp
  src/crypto/aes.cpp
  src/crypto/cipher.cpp
  src/io/transaction.cpp)
target_compile_features(ncmdump_core PUBLIC cxx_std_20)
target_include_directories(ncmdump_core PUBLIC src)
target_link_libraries(ncmdump_core PRIVATE TagLib::tag nlohmann_json::nlohmann_json)

add_executable(ncmdump src/cli/main.cpp)
target_compile_definitions(ncmdump PRIVATE NCMDUMP_VERSION="${NCMDUMP_VERSION}")
target_link_libraries(ncmdump PRIVATE ncmdump_core cxxopts::cxxopts)
install(TARGETS ncmdump RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(WIN32)
  target_sources(ncmdump PRIVATE src/platform/windows.cpp)
  if(MINGW)
    target_link_options(ncmdump PRIVATE -municode)
  endif()
endif()

option(NCMDUMP_BUILD_SHARED "Build and install the shared C API" ${WIN32})
if(NCMDUMP_BUILD_SHARED)
  set_target_properties(ncmdump_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
  add_library(ncmdump_lib SHARED src/dll/api.cpp)
  if(WIN32)
    set_target_properties(ncmdump_lib PROPERTIES PREFIX "" OUTPUT_NAME libncmdump)
  else()
    set_target_properties(ncmdump_lib PROPERTIES OUTPUT_NAME ncmdump)
  endif()
  target_compile_definitions(ncmdump_lib PRIVATE NCMDUMP_EXPORTS)
  target_include_directories(ncmdump_lib PUBLIC include)
  target_link_libraries(ncmdump_lib PRIVATE ncmdump_core)
  install(TARGETS ncmdump_lib RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
          LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
          ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
  if(WIN32)
    install(FILES include/ncmdump/libncmdump.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ncmdump)
  else()
    install(FILES include/ncmdump/libncmdump.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} RENAME ncmdump)
  endif()
endif()

option(NCMDUMP_BUILD_GUI "Build the KerneTile desktop app" OFF)
if(NCMDUMP_BUILD_GUI)
  add_subdirectory(src/gui)
endif()

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
