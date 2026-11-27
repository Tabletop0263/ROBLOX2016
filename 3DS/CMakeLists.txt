cmake_minimum_required(VERSION 3.5)
project(roblox3ds C CXX)

# 3DS/CMakeLists.txt — Nintendo 3DS platform build configuration
# Builds the libctru-based platform stubs and a minimal test runner.
# Requires devkitPro (DEVKITPRO) with libctru and portlibs/3ds installed.

# --- 3DS platform object library -------------------------------------------
include_directories(../Base/rbx/Nintendo3DS)
include_directories(../App/util/Nintendo3DS)
include_directories(../ClientShared/Nintendo3DS)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

set(PLATFORM_SOURCES
  src/main.cpp
  src/Platform.cpp
  src/Audio.cpp
  src/Input.cpp
  src/Network.cpp

  ../Base/rbx/Nintendo3DS/SystemUtil.cpp
  ../Base/rbx/Nintendo3DS/Crypt.cpp

  ../App/util/Nintendo3DS/FileSystem.cpp
  ../App/util/Nintendo3DS/MemoryStats.cpp
  ../App/util/Nintendo3DS/StringConv.cpp
  ../App/util/Nintendo3DS/ProgramMemoryChecker.cpp

  ../ClientShared/Nintendo3DS/CookiesEngine.cpp
)

set(PLATFORM_HEADERS
  include/Platform.h
  include/Audio.h
  include/Input.h
  include/Network.h

  ../Base/rbx/Nintendo3DS/SystemUtil.h
  ../Base/rbx/Nintendo3DS/Crypt.h

  ../App/util/Nintendo3DS/FileSystem.h
  ../App/util/Nintendo3DS/MemoryStats.h
  ../App/util/Nintendo3DS/StringConv.h
  ../App/util/Nintendo3DS/ProgramMemoryChecker.h

  ../ClientShared/Nintendo3DS/CookiesEngine.h
)

add_library(Platform3DS OBJECT ${PLATFORM_SOURCES} ${PLATFORM_HEADERS})

target_link_libraries(Platform3DS
  ${DEPENDENCIES_3DS}
)

set_target_properties(Platform3DS PROPERTIES
  LINKER_LANGUAGE CXX
)

# --- Test runner executable ------------------------------------------------
# Builds a minimal 3DS test runner (3DS executable) that exercises the
# platform stubs and runs run_tests().
#
# Usage: run `make` with _3DS=ON, then load the resulting .3dsx on hardware
# or in citra emulator.

set(TEST_SOURCES
  test/main.cpp
)

add_executable(roblox3ds_test ${TEST_SOURCES} $<TARGET_OBJECTS:Platform3DS>)

target_link_libraries(roblox3ds_test
  ${DEPENDENCIES_3DS}
)

set_target_properties(roblox3ds_test PROPERTIES
  LINKER_LANGUAGE CXX
  SUFFIX ".3dsx"
)

# --- Convenience target: run tests under citra (if available) --------------
add_custom_target(run_3ds_tests
  COMMAND ${CMAKE_COMMAND} -E echo "3DS test runner built: ${CMAKE_CURRENT_BINARY_DIR}/roblox3ds_test.3dsx"
  COMMAND ${CMAKE_COMMAND} -E echo "Load roblox3ds_test.3dsx on 3DS hardware or run under citra."
  DEPENDS roblox3ds_test
  COMMENT "3DS test runner ready."
)
