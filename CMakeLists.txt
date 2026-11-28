cmake_minimum_required(VERSION 3.10 FATAL_ERROR)

message(STATUS "=== CMAKE DEBUG: Starting CMakeLists.txt ===")
message(STATUS "=== CMAKE DEBUG: CMAKE_SYSTEM_NAME=${CMAKE_SYSTEM_NAME}")
message(STATUS "=== CMAKE DEBUG: _3DS=${_3DS}")
message(STATUS "=== CMAKE DEBUG: CONTRIB_PATH=${CONTRIB_PATH}")
message(STATUS "=== CMAKE DEBUG: RBX_STL_INCLUDE_DIRS=${RBX_STL_INCLUDE_DIRS}")

project(roblox VERSION 1.0 LANGUAGES C CXX)
message(STATUS "=== CMAKE DEBUG: After project(), UNIX=${UNIX}")

# Disable ASM language (no assembly sources; cross-compiler ASM detection
# fails instantly for ARMv6K targets).
set(CMAKE_ASM_COMPILER_WORKS TRUE)
set(CMAKE_ASM_COMPILER armv6k-3ds-gcc)

if(NOT UNIX)
  message(FATAL_ERROR "Unsupported platform.")
endif(NOT UNIX)

list(APPEND CMAKE_PREFIX_PATH "${CONTRIB_PATH}")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake/Modules")
message(STATUS "=== CMAKE DEBUG: After list(APPEND CMAKE_PREFIX_PATH), CONTRIB_PATH=${CONTRIB_PATH}")

# Set the CONTRIB_PATH from ENV.
if(NOT CONTRIB_PATH)
  file(TO_CMAKE_PATH "$ENV{CONTRIB_PATH}" CONTRIB_PATH)
endif(NOT CONTRIB_PATH)
if(NOT CONTRIB_PATH)
  message(FATAL_ERROR "CONTRIB_PATH is not set")
endif(NOT CONTRIB_PATH)
file(TO_CMAKE_PATH "${CONTRIB_PATH}" CONTRIB_PATH)
message(STATUS "=== CMAKE DEBUG: After CONTRIB_PATH resolution, CONTRIB_PATH=${CONTRIB_PATH}")

message(STATUS "CONTRIB_PATH=${CONTRIB_PATH}")

string(TOLOWER ${CMAKE_BUILD_TYPE} RBX_BUILD_TYPE)

if(ANDROID)
  message(STATUS "ANDROID_TOOLCHAIN_NAME=${ANDROID_TOOLCHAIN_NAME}")
  message(STATUS "ANDROID_STL=${ANDROID_STL}")
  message(STATUS "ANDROID_ABI=${ANDROID_ABI}")
  message(STATUS "ANDROID_NATIVE_API_LEVEL=${ANDROID_NATIVE_API_LEVEL}")
  message(STATUS "ANDROID_SYSROOT=${ANDROID_SYSROOT}")
  message(STATUS "ANDROID_EXCEPTIONS=${ANDROID_EXCEPTIONS}")
  message(STATUS "ANDROID_RTTI=${ANDROID_RTTI}")
  message(STATUS "ANDROID_NDK_HOST_X64=${ANDROID_NDK_HOST_X64}")
endif(ANDROID)

if(_3DS)
  message(STATUS "3DS_TARGET=armv6k-3ds")
  message(STATUS "3DS_DEPENDENCIES=${DEPENDENCIES_3DS}")
endif(_3DS)
message(STATUS "CMAKE_SYSROOT=${CMAKE_SYSROOT}")
message(STATUS "CMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH}")
if(NOT RBX_STL_INCLUDE_DIRS)
  if(_3DS)
    # devkitARM newlib toolchain may not report a STL include path via
    # -print-file-name=include. Use the toolchain's include directory instead.
    if(DEFINED ENV{DEVKITPRO})
      set(RBX_STL_INCLUDE_DIRS "$ENV{DEVKITPRO}/devkitARM/arm-none-eabi/include")
    else()
      set(RBX_STL_INCLUDE_DIRS "/opt/devkitpro/devkitARM/arm-none-eabi/include")
    endif()
    message(STATUS "RBX_STL_INCLUDE_DIRS auto-detected for 3DS: ${RBX_STL_INCLUDE_DIRS}")
  else()
    message(FATAL_ERROR "RBX_STL_INCLUDE_DIRS must be set to stdlib directories.")
  endif()
else()
  message(STATUS "RBX_STL_INCLUDE_DIRS=")
  set(_RBX_STL_INCLUDE_PATTERNS "")
  foreach(dir ${RBX_STL_INCLUDE_DIRS})
    message(STATUS "    ${dir}")
    list(APPEND _RBX_STL_INCLUDE_PATTERNS "${dir}/*")
  endforeach()
endif(NOT RBX_STL_INCLUDE_DIRS)

# Include any modules we'll need.
include(ListFilter)
include(IncludeProjectFiles)
include(Boost)
include(FMOD)
include(SSL)
include(SDL2)
message(STATUS "=== CMAKE DEBUG: About to include ListFilter ===")
include(ListFilter)
message(STATUS "=== CMAKE DEBUG: ListFilter included ===")
include(IncludeProjectFiles)
message(STATUS "=== CMAKE DEBUG: IncludeProjectFiles included ===")
include(Boost)
message(STATUS "=== CMAKE DEBUG: Boost included ===")
include(FMOD)
message(STATUS "=== CMAKE DEBUG: FMOD included ===")
include(SSL)
message(STATUS "=== CMAKE DEBUG: SSL included ===")
include(SDL2)
message(STATUS "=== CMAKE DEBUG: SDL2 included ===")

if(NOT RBX_SETTINGS_INITIALIZED)
  if(UNIX)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fvisibility=hidden" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fvisibility=hidden" CACHE STRING "" FORCE)

    set(CMAKE_ECLIPSE_MAKE_ARGUMENTS "-j -l4")
  endif(UNIX)

  if(ANDROID)
    # Use the stdlib with exception handling and rtti if we're building
    # for Android.  This is set in the configure_android script.

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -mfloat-abi=softfp -MMD -MP" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mfloat-abi=softfp -MMD -MP" CACHE STRING "" FORCE)

    # Because we want to use breakpad, let's even put debug symbols into our release builds.
    # These will be stripped out by the NDK when we package up an APK.
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -g" CACHE STRING "" FORCE)
  endif(ANDROID)

  if(_3DS)
    # 3DS ARM11: no exceptions/RTTI, hard float, VFP, function/data sections.
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -D_3DS -D__3DS__ -ffunction-sections -fdata-sections -std=gnu11 -O2 -Wall -Wno-unused-parameter" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -D_3DS -D__3DS__ -ffunction-sections -fdata-sections -std=gnu++11 -O2 -Wall -Wno-unused-parameter -fno-rtti -fno-exceptions" CACHE STRING "" FORCE)
  endif(_3DS)

  # By default, try to get all warnings.  In the future, treat them as errors.
  # Ignore some warnings that currently are in a lot of our code base.
  # set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Werror" CACHE STRING "" FORCE)
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall" CACHE STRING "" FORCE)
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-unknown-pragmas -Wno-unused-variable -Wno-unused-local-typedefs -Wno-main" CACHE STRING "" FORCE)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-reorder -Wno-unused-local-typedefs" CACHE STRING "" FORCE)

  # Enable C++11 with GNU extensions
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=gnu++11" CACHE STRING "" FORCE)

  set(RBX_SETTINGS_INITIALIZED TRUE CACHE INTERNAL "" FORCE)
endif(NOT RBX_SETTINGS_INITIALIZED)

if(${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
  set(APPLE ON)
  if (${CMAKE_SYSTEM_PROCESSOR} MATCHES "arm")
    set(APPLE_IOS ON)
  endif()
endif()

message(STATUS "=== CMAKE DEBUG: About include_project_files at line 118 ===")
message(STATUS "=== CMAKE DEBUG: CMAKE_SYSROOT=${CMAKE_SYSROOT}")
message(STATUS "=== CMAKE DEBUG: RBX_STL_INCLUDE_DIRS=${RBX_STL_INCLUDE_DIRS}")
include_project_files(SystemHeaders "${CMAKE_SYSROOT}/usr/include/*.h;${RBX_STL_INCLUDE_DIRS}")
message(STATUS "=== CMAKE DEBUG: include_project_files done ===")

# Add some subdirectories that should have CMakeLists.txt in them.
message(STATUS "=== CMAKE DEBUG: About to add subdirectories ===")
if(WIN32)
  add_subdirectory(DeviceCaps)
endif(WIN32)

if(NOT _3DS)
add_subdirectory(boostlibs)
add_subdirectory(ClientShared)
add_subdirectory(Base)
add_subdirectory(Log)
add_subdirectory(Rendering)
add_subdirectory(Network)
add_subdirectory(App)
add_subdirectory(Android)
add_subdirectory(App.BulletPhysics)
endif(NOT _3DS)

if(_3DS)
  add_subdirectory(3DS)
message(STATUS "=== CMAKE DEBUG: add_subdirectory(3DS) ===")
endif(_3DS)

if(NOT _3DS)
message(STATUS "=== CMAKE DEBUG: About to configure platform external dependencies ===")
# Configure platform's external dependencies.
if(UNIX)
  if(ANDROID)
    include(Curl)
    include_project_files(curl "${CURL_ROOT}/include/*.h")
    # find_package(CURL)
    set(DEPENDENCIES "${DEPENDENCIES} \"${CURL_ROOT}/lib/libcurl.a\"")
    set(DEPENDENCIES "${DEPENDENCIES} \"${SSL_ROOT}/lib/libssl.a\"")
    set(DEPENDENCIES "${DEPENDENCIES} \"${SSL_ROOT}/lib/libcrypto.a\"")

    include(Breakpad)
    set(DEPENDENCIES "${DEPENDENCIES} \"${BREAKPAD_LIB_ROOT}/libbreakpad_client.a\"")

    set(DEPENDENCIES "${DEPENDENCIES} -landroid")
    set(DEPENDENCIES "${DEPENDENCIES} -lGLESv2")
    set(DEPENDENCIES "${DEPENDENCIES} -lEGL")
    set(DEPENDENCIES "${DEPENDENCIES} -llog")
  else()
    set(DEPENDENCIES "${DEPENDENCIES} -lGLESv2")
  endif(ANDROID)

  if(RBX_BUILD_TYPE MATCHES "release")
    set(DEPENDENCIES "${DEPENDENCIES} -lfmod")
  else()
    set(DEPENDENCIES "${DEPENDENCIES} -lfmodL")
  endif()
  
  set(DEPENDENCIES "${DEPENDENCIES} -lz")
endif(UNIX)

add_library(roblox SHARED
  $<TARGET_OBJECTS:boost>
  $<TARGET_OBJECTS:Base>
  $<TARGET_OBJECTS:Log>
  $<TARGET_OBJECTS:App>
  $<TARGET_OBJECTS:Network>
  $<TARGET_OBJECTS:G3D>
  $<TARGET_OBJECTS:AppDraw>
  $<TARGET_OBJECTS:RbxG3D>
  $<TARGET_OBJECTS:GfxBase>
  $<TARGET_OBJECTS:GfxCore>
  $<TARGET_OBJECTS:GfxRender>
  $<TARGET_OBJECTS:Android>
  $<TARGET_OBJECTS:App.BulletPhysics>)
set_target_properties(roblox PROPERTIES LINKER_LANGUAGE CXX)

# Setup linker flag.
if(UNIX)
  set(RBX_LINKER_DEPENDENCY_FLAGS "-Wl,--no-whole-archive,--no-gc-sections")
endif(UNIX)

string(STRIP "${DEPENDENCIES}" deps_strip_str)
target_link_libraries(roblox
  ${RBX_LINKER_DEPENDENCY_FLAGS} ${deps_strip_str})
endif(NOT _3DS)
