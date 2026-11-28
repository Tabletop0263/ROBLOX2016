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
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/source/ui)

# NOTE: src/main.cpp is deliberately NOT part of this object library. Both it
# and test/main.cpp define main(), so linking it into the test runner gave
# "multiple definition of main" (and an unresolved rbloxMain). It belongs to
# the real client target, see roblox3ds below.
set(PLATFORM_SOURCES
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

  # UI framework (source/ui/)
  source/ui/ui.cpp
  source/ui/uirender.cpp
  source/ui/uitheme.cpp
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

# The link step produces an ELF. Naming it ".3dsx" does not make it one,
# so build "roblox3ds_test.elf" and convert it with 3dsxtool.
set_target_properties(roblox3ds_test PROPERTIES
  LINKER_LANGUAGE CXX
  SUFFIX ".elf"
)

find_program(THREEDSXTOOL 3dsxtool
  HINTS $ENV{DEVKITPRO}/tools/bin /opt/devkitpro/tools/bin)
if(THREEDSXTOOL)
  add_custom_command(TARGET roblox3ds_test POST_BUILD
    COMMAND ${THREEDSXTOOL}
            $<TARGET_FILE:roblox3ds_test>
            $<TARGET_FILE_DIR:roblox3ds_test>/roblox3ds_test.3dsx
    COMMENT "Converting roblox3ds_test.elf -> roblox3ds_test.3dsx")
else()
  message(WARNING "3dsxtool not found (install devkitPro package 3dstools): "
                  "only an .elf will be produced")
endif()

# --- UI demo executable -------------------------------------------------------
# Builds the placeholder UI demo (src/main.cpp) as a loadable 3DS executable.
# Shows all 6 screens navigable on hardware/citra. Requires the test target
# to build successfully first (see CI workflow).
set(UI_SOURCES
  src/main.cpp
)

add_executable(roblox3ds_ui ${UI_SOURCES} $<TARGET_OBJECTS:Platform3DS>)

target_link_libraries(roblox3ds_ui
  ${DEPENDENCIES_3DS}
)

set_target_properties(roblox3ds_ui PROPERTIES
  LINKER_LANGUAGE CXX
  SUFFIX ".elf"
)

find_program(THREEDSXTOOL 3dsxtool
  HINTS $ENV{DEVKITPRO}/tools/bin /opt/devkitpro/tools/bin)
if(THREEDSXTOOL)
  add_custom_command(TARGET roblox3ds_ui POST_BUILD
    COMMAND ${THREEDSXTOOL}
            $<TARGET_FILE:roblox3ds_ui>
            $<TARGET_FILE_DIR:roblox3ds_ui>/roblox3ds_ui.3dsx
    COMMENT "Converting roblox3ds_ui.elf -> roblox3ds_ui.3dsx")
else()
  message(WARNING "3dsxtool not found (install devkitPro package 3dstools): "
                  "only an .elf will be produced for roblox3ds_ui")
endif()

# --- Real client (needs rbloxMain from App/) ----------------------------------
option(RBX_BUILD_3DS_CLIENT "Build the 3DS client executable (needs rbloxMain)" OFF)
if(RBX_BUILD_3DS_CLIENT)
  add_executable(roblox3ds src/main.cpp $<TARGET_OBJECTS:Platform3DS>)
  target_link_libraries(roblox3ds ${DEPENDENCIES_3DS})
  set_target_properties(roblox3ds PROPERTIES LINKER_LANGUAGE CXX SUFFIX ".elf")
endif()

# --- Convenience target: run tests under citra (if available) --------------
add_custom_target(run_3ds_tests
  COMMAND ${CMAKE_COMMAND} -E echo "3DS test runner built: ${CMAKE_CURRENT_BINARY_DIR}/roblox3ds_test.3dsx"
  COMMAND ${CMAKE_COMMAND} -E echo "Load roblox3ds_test.3dsx on 3DS hardware or run under citra."
  DEPENDS roblox3ds_test
  COMMENT "3DS test runner ready."
)
