# =====================================================================
# CMake toolchain file for Nintendo 3DS cross-compilation
# Target: ARM11 MPCore (ARMv6K), 3DS system libraries via libctru
# Host:   Any (cross-compile)
#
# Usage:
#   cmake -DCMAKE_TOOLCHAIN_FILE=toolchain/3ds.cmake -DCONTRIB_PATH=<devkitPro portlibs> ..
#
# Required environment variables (set by devkitpro-pacman or manually):
#   DEVKITPRO   -> root of devkitPro installation (e.g. /opt/devkitpro)
#   DEVKITARM   -> $DEVKITPRO/devkitARM (ARM9/ARM7 toolchain, not primary)
#
# The primary 3DS compiler is armv6k-3ds-gcc/g++ (ARM11 target).
# =====================================================================

# --- Target system -----------------------------------------------------
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR armv6k)

# Sysroot for cross-compilation (avoids try-compile failures)
if(DEFINED ENV{DEVKITPRO})
  set(CMAKE_SYSROOT "$ENV{DEVKITPRO}/devkitARM/arm-none-eabi")
else()
  set(CMAKE_SYSROOT "/opt/devkitpro/devkitARM/arm-none-eabi")
endif()

# Skip try-compile checks for cross-compilation
set(CMAKE_C_COMPILER_WORKS TRUE CACHE INTERNAL "" FORCE)
set(CMAKE_CXX_COMPILER_WORKS TRUE CACHE INTERNAL "" FORCE)


# --- Cross-compiler paths ---------------------------------------------
# Prefer devkitPro-provided compilers; fall back to clang with ARM target.
if(DEFINED ENV{DEVKITPRO})
  set(_DKP "$ENV{DEVKITPRO}")
else()
  set(_DKP "/opt/devkitpro")
endif()

find_program(_ARM_CC armv6k-3ds-gcc)
find_program(_ARM_CXX armv6k-3ds-g++)
find_program(_ARM_AR  armv6k-3ds-gcc-ar)
find_program(_ARM_STRIP armv6k-3ds-strip)
find_program(_ARM_RANLIB armv6k-3ds-ranlib)
find_program(_ARM_OBJCOPY armv6k-3ds-objcopy)
find_program(_ARM_NM armv6k-3ds-nm)
find_program(_ARM_SIZE armv6k-3ds-size)

if(_ARM_CC)
  set(CMAKE_C_COMPILER   "${_ARM_CC}")
  set(CMAKE_CXX_COMPILER "${_ARM_CXX}")
  set(CMAKE_AR           "${_ARM_AR}")
  set(CMAKE_STRIP        "${_ARM_STRIP}")
  set(CMAKE_RANLIB       "${_ARM_RANLIB}")
  set(CMAKE_OBJCOPY      "${_ARM_OBJCOPY}")
  set(CMAKE_NM           "${_ARM_NM}")
  set(CMAKE_SIZE         "${_ARM_SIZE}")
  # Compiler already verified via WORKS vars; skip try-compile
else()
  # Fallback: clang targeting arm-none-eabi with ARMv6K CPU
  message(STATUS "armv6k-3ds-gcc not found; falling back to clang arm-none-eabi target")
  set(CMAKE_C_COMPILER   aarch64-linux-android-clang)
  set(CMAKE_CXX_COMPILER aarch64-linux-android-clang++)
  set(CMAKE_C_COMPILER_TARGET   arm-none-eabi)
  set(CMAKE_CXX_COMPILER_TARGET arm-none-eabi)
  set(CMAKE_C_COMPILER_AR   llvm-ar)
  set(CMAKE_CXX_COMPILER_AR   llvm-ar)
  set(CMAKE_C_COMPILER_RANLIB   llvm-ranlib)
  set(CMAKE_CXX_COMPILER_RANLIB llvm-ranlib)
  set(CMAKE_C_COMPILER_STRIP   llvm-strip)
  set(CMAKE_CXX_COMPILER_STRIP llvm-strip)
endif()

# --- Cross-compilation mode -------------------------------------------
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

# --- devkitPro include/library paths ----------------------------------
if(DEFINED ENV{DEVKITPRO})
  set(_DKP_PORTLIBS "$ENV{DEVKITPRO}/portlibs/3ds")
  set(_DKP_LIBCTRU  "$ENV{DEVKITPRO}/libctru")
else()
  set(_DKP_PORTLIBS "/opt/devkitpro/portlibs/3ds")
  set(_DKP_LIBCTRU  "/opt/devkitpro/libctru")
endif()

if(EXISTS "${_DKP_PORTLIBS}")
  list(APPEND CMAKE_FIND_ROOT_PATH "${_DKP_PORTLIBS}")
  include_directories("${_DKP_PORTLIBS}/include")
  link_directories("${_DKP_PORTLIBS}/lib")
endif()

if(EXISTS "${_DKP_LIBCTRU}")
  include_directories("${_DKP_LIBCTRU}/include")
  link_directories("${_DKP_LIBCTRU}/lib")
endif()

# --- Compiler flags for 3DS ARM11 -------------------------------------
set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS}   -march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -DARM11 -D_3DS -D__3DS__ -ffunction-sections -fdata-sections -std=gnu11 -O2 -Wall -Wno-unused-parameter")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -DARM11 -D_3DS -D__3DS__ -ffunction-sections -fdata-sections -std=gnu++11 -O2 -Wall -Wno-unused-parameter -fno-rtti -fno-exceptions")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--gc-sections")

# --- Required 3DS libraries -------------------------------------------
# libctru is a single monolithic archive containing ndsp (audio), soc
# (sockets), http (httpc), gfx, hid, apt, fs, etc. There are no separate
# libndsp/libsoc/libhttp archives.
# Use the absolute path to libctru.a because CMAKE_FIND_ROOT_PATH_MODE_LIBRARY
# is ONLY, which blocks -lctru resolution (libctru isn't in find root path).
if(EXISTS "${_DKP_LIBCTRU}/lib/libctru.a")
  set(_LIBCTRU_LIB "${_DKP_LIBCTRU}/lib/libctru.a")
else()
  set(_LIBCTRU_LIB -lctru)
endif()

# devkitarm-crtls provides 3dsx.ld (linker script defining TLS symbols like
# __tls_start/__tdata_align/__tls_end/__tdata_lma/__tdata_lma_end) and
# 3dsx_crt0.o (startfile defining _apt_appid/_service_ptr/_system_runflags).
# These were previously pulled in by -specs=3dsx.specs, which conflicts with
# GCC 16. Reference them directly: startfiles as positional link inputs, and
# 3dsx.ld via -T passed through target_link_options in 3DS/CMakeLists.txt
# (CMAKE_EXE_LINKER_FLAGS didn't reliably reach ld as -T).
set(_3DSX_LD "${_DKP}/devkitARM/arm-none-eabi/lib/3dsx.ld")
set(_3DSX_CRT0 "${_DKP}/devkitARM/arm-none-eabi/lib/armv6k/fpu/3dsx_crt0.o")
set(_CRTI_OBJ "${_DKP}/devkitARM/arm-none-eabi/lib/crti.o")
set(_CRTBEGIN_OBJ "${_DKP}/devkitARM/arm-none-eabi/lib/crtbegin.o")

# Startfiles (entry point + init/fini) must come before objects on link line.
set(_3DS_STARTFILES "")
if(EXISTS "${_3DSX_CRT0}")
  list(APPEND _3DS_STARTFILES "${_3DSX_CRT0}")
endif()
if(EXISTS "${_CRTI_OBJ}")
  list(APPEND _3DS_STARTFILES "${_CRTI_OBJ}")
endif()
if(EXISTS "${_CRTBEGIN_OBJ}")
  list(APPEND _3DS_STARTFILES "${_CRTBEGIN_OBJ}")
endif()

set(DEPENDENCIES_3DS
  ${_3DS_STARTFILES}  # 3DS startfiles: 3dsx_crt0.o crti.o crtbegin.o
  ${_LIBCTRU_LIB}     # libctru: system services + ndsp + soc + httpc + everything
  -lm           # libm
  -lc           # newlib libc
)

# Linker script 3dsx.ld defines TLS symbols (__tls_start, __tdata_align,
# __tls_end, ...) and 3DS memory layout. These were previously pulled in by
# -specs=3dsx.specs (conflicts with GCC 16). Pass -T as a linker flag string
# (CMake passes -T-prefixed items directly to ld; positional .ld would be
# treated as an object file, breaking layout -> 'Non-contiguous segments!').
if(EXISTS "${_3DSX_LD}")
  set(DEPENDENCIES_3DS "${DEPENDENCIES_3DS} -T${_3DSX_LD}")
endif()

# Mark cache variables for parent CMakeLists to read
set(DEVKITPRO_ROOT "${_DKP}" CACHE STRING "devkitPro root path")
set(DEPENDENCIES_3DS "${DEPENDENCIES_3DS}" CACHE INTERNAL "3DS linker dependencies")

message(STATUS "3DS toolchain: target=armv6k, DEVKITPRO=${_DKP}")
message(STATUS "3DS toolchain: C compiler=${CMAKE_C_COMPILER}")
message(STATUS "3DS toolchain: CXX compiler=${CMAKE_CXX_COMPILER}")
