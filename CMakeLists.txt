# /*
# For more information, please see: http://software.sci.utah.edu
# 
# The MIT License
# 
# Copyright (c) 2026 Scientific Computing and Imaging Institute,
# University of Utah.
# 
# 
# Permission is hereby granted, free of charge, to any person obtaining a
# copy of this software and associated documentation files (the "Software"),
# to deal in the Software without restriction, including without limitation
# the rights to use, copy, modify, merge, publish, distribute, sublicense,
# and/or sell copies of the Software, and to permit persons to whom the
# Software is furnished to do so, subject to the following conditions:
# 
# The above copyright notice and this permission notice shall be included
# in all copies or substantial portions of the Software.
# 
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
# OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
# THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
# FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
# DEALINGS IN THE SOFTWARE.
# */

# This is an CMake configuration file for FluoRender

cmake_minimum_required(VERSION 3.10)

# Version info (UI only)
set(FLUORENDER_VERSION_MAJOR 2)
set(FLUORENDER_VERSION_MINOR 35)
set(FLUORENDER_VERSION_PATCH 0)
set(FLUORENDER_VERSION_STRING "2.35")
set(FLUORENDER_COPYRIGHT "June 2026")
set(FLUORENDER_TITLE "FluoRender")

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/FluoRender/FluoRender/Version.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/Generated/Version.h
    @ONLY
)

if (MSVC)
  add_compile_definitions(CMAKE_INTDIR=.)
endif()

# option to build with multithreading
SET(USE_MP_COMPILE "0" CACHE STRING "Number of parallel jobs for building")
# Convert the string to a number
math(EXPR MP_THREADS "${USE_MP_COMPILE}")

#??
if (NOT WIN32 AND NOT APPLE)
  SET(ENABLE_GDB OFF CACHE BOOL "Enable GDB")
  if (ENABLE_GDB)
    set(CMAKE_BUILD_TYPE Debug)
    set(CMAKE_C_FLAGS_DEBUG "-g -O0")
    set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")
  endif()
endif()

if (WIN32)
# to build for Win7, disable xinput
  SET(USE_XINPUT ON CACHE BOOL "Use Xinput on Windows")
  if (USE_XINPUT)
    add_definitions(-DUSE_XINPUT=1)
  endif()
# option to build tester
  SET(BUILD_TESTER OFF CACHE BOOL "Enable building the tester")
endif()

# for MSVC builds
if(WIN32)
  if(MSVC)
    SET(MSVC_INCREMENTAL_DEFAULT OFF)
  endif()
endif()

if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "13.3" CACHE STRING "Minimum OS X deployment version")

  # Detect native architecture
  execute_process(
    COMMAND uname -m
    OUTPUT_VARIABLE NATIVE_ARCH
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )

  # Map uname output to CMake architecture
  if(NATIVE_ARCH STREQUAL "arm64")
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "Target architecture" FORCE)
  elseif(NATIVE_ARCH STREQUAL "x86_64")
    set(CMAKE_OSX_ARCHITECTURES "x86_64" CACHE STRING "Target architecture" FORCE)
  else()
    message(WARNING "Unknown architecture: ${NATIVE_ARCH}. Defaulting to x86_64.")
    set(CMAKE_OSX_ARCHITECTURES "x86_64" CACHE STRING "Target architecture" FORCE)
  endif()
endif()

project(FluoRender)

IF((COMMAND cmake_policy) AND NOT (CMAKE_MAJOR_VERSION LESS 3))
  CMAKE_POLICY(SET CMP0040 NEW)
  CMAKE_POLICY(SET CMP0043 NEW)
ENDIF()

set(CMAKE_VERBOSE_MAKEFILE ON)
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Modules/")

if(UNIX OR APPLE OR MINGW)
  set(ARCHITECTURE 64)
elseif(WIN32)
  if(${CMAKE_SIZEOF_VOID_P} MATCHES "8")
    set(ARCHITECTURE 64)
  else()
    set(ARCHITECTURE 32)
  endif()
endif()

#windows
if(WIN32)
add_definitions(-D_WIN32_WINNT=0x0602)
add_definitions(-D_HAS_STD_BYTE=0)
endif()

# output directories
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BUILD_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BUILD_DIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

cmake_path(GET FluoRender_SOURCE_DIR PARENT_PATH PARENT_DIR)

# static compile
add_compile_definitions(STATIC_COMPILE)
add_compile_definitions(LX_STATIC_LINKING)

# ---- GLAD setup ----
set(GLAD_DIR ${CMAKE_CURRENT_SOURCE_DIR}/FluoRender/Glad)
# Core GLAD source (always required)
set(GLAD_SOURCES
    ${GLAD_DIR}/src/gl.c
)
# Platform-specific additions
if (WIN32)
    list(APPEND GLAD_SOURCES
        ${GLAD_DIR}/src/wgl.c
    )
endif()
# Create library
add_library(glad STATIC ${GLAD_SOURCES})
# Include directories
target_include_directories(glad PUBLIC
    ${GLAD_DIR}/include
)
# Optional: make intent explicit
target_compile_definitions(glad PRIVATE
    $<$<PLATFORM_ID:Windows>:GLAD_PLATFORM_WIN32>
    $<$<PLATFORM_ID:Linux>:GLAD_PLATFORM_LINUX>
    $<$<PLATFORM_ID:Darwin>:GLAD_PLATFORM_MACOS>
)

# OpenGL
set(OpenGL_GL_PREFERENCE GLVND)
find_package(OpenGL REQUIRED)

# zlib
# Try legacy standalone zlib first (all platforms)
file(GLOB ZLIB_DIRS "${PARENT_DIR}/zlib*")

if(ZLIB_DIRS)
    list(GET ZLIB_DIRS 0 ZLIB_DIR)
    set(ZLIB_INCLUDE_DIR "${ZLIB_DIR}")

    if(WIN32)
        file(GLOB ZLIB_RELEASE_LIBRARIES ${ZLIB_DIR}/build/Release/*.lib)
        file(GLOB ZLIB_DEBUG_LIBRARIES   ${ZLIB_DIR}/build/Debug/*.lib)
        set(ZLIB_LIBRARY
            $<$<CONFIG:Release>:${ZLIB_RELEASE_LIBRARIES}>
            $<$<CONFIG:Debug>:${ZLIB_DEBUG_LIBRARIES}>)
    else()
        # macOS / Linux legacy static build
        set(ZLIB_LIBRARY "${ZLIB_DIR}/libz.a")
    endif()

    set(ZLIB_FOUND TRUE)
    message(STATUS "Using standalone zlib at: ${ZLIB_DIR}")

else()
    # No local zlib found
    if(UNIX AND NOT APPLE)
        # Linux fallback: system zlib
        find_package(ZLIB REQUIRED)
        message(STATUS "Using system zlib (Linux): ${ZLIB_VERSION}")
    else()
        message(FATAL_ERROR "Standalone zlib not found and no system fallback enabled on this platform")
    endif()
endif()

# wxWidgets
file(GLOB WXWIDGETS_DIRS "${PARENT_DIR}/wxWidgets*")
list(GET WXWIDGETS_DIRS 0 WXWIDGETS_DIR)  # Get the first match
message(STATUS "wxWidgets directory: ${WXWIDGETS_DIR}")
if(WIN32)
    # Windows-specific settings
    set(wxWidgets_ROOT_DIR ${WXWIDGETS_DIR})
    set(wxWidgets_LIB_DIR ${WXWIDGETS_DIR}/lib/vc_x64_lib)
    set(wxWidgets_INCLUDE_DIRS ${WXWIDGETS_DIR}/include)
    if(${CMAKE_BUILD_TYPE} MATCHES "Release")
      set(wxWidgets_CONFIGURATION mswu)
    elseif(${CMAKE_BUILD_TYPE} MATCHES "Debug")
      set(wxWidgets_CONFIGURATION mswud)
    endif()
else()
    set(wxWidgets_ROOT_DIR ${WXWIDGETS_DIR})
    set(wxWidgets_CONFIG_EXECUTABLE ${WXWIDGETS_DIR}/mybuild/wx-config)
    set(wxWidgets_LIB_DIR ${WXWIDGETS_DIR}/mybuild/lib)
endif()
#set(wxWidgets_USE_REL_AND_DBG ON)
set(wxWidgets_USE_STATIC ON)
find_package(wxWidgets COMPONENTS core base aui html xml adv gl stc scintilla REQUIRED)
include(${wxWidgets_USE_FILE})
# Prevent wxWidgets from injecting its library directory as an rpath
set(CMAKE_INSTALL_RPATH "")
set(CMAKE_BUILD_RPATH "")
set(CMAKE_SKIP_RPATH TRUE)
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH FALSE)
add_definitions(-DUNICODE)
add_definitions(-D_UNICODE)
# solution for wxWidgets linking "ambiguous" errors
add_definitions(-D_WCHAR_H_CPLUSPLUS_98_CONFORMANCE_)
# fix the library names for OSX if needed.
if(APPLE)
  foreach(arg ${wxWidgets_LIBRARIES})
    set(wxlib_out "${wxlib_out} ${arg}")
  endforeach()
  string(STRIP ${wxlib_out} wxWidgets_LIBRARIES)
  string(REGEX REPLACE "wx_osx_cocoau_scintilla" "wxscintilla"
    wxWidgets_LIBRARIES ${wxWidgets_LIBRARIES})
elseif(UNIX OR MINGW)
  foreach(arg ${wxWidgets_LIBRARIES})
    set(wxlib_out "${wxlib_out} ${arg}")
  endforeach()
  string(STRIP ${wxlib_out} wxWidgets_LIBRARIES)
  string(REGEX REPLACE "wx_gtk3u_scintilla" "wxscintilla"
    wxWidgets_LIBRARIES ${wxWidgets_LIBRARIES})
endif()
# libtiff
if(WIN32)
    set(Tiff_DIR ${wxWidgets_ROOT_DIR}/src/tiff/libtiff)
    set(TIFF_INCLUDE_DIR ${wxWidgets_ROOT_DIR}/src/tiff/libtiff)
    set(PNG_PNG_INCLUDE_DIR ${wxWidgets_ROOT_DIR}/src/png)
    set(JPEG_INCLUDE_DIR ${wxWidgets_ROOT_DIR}/src/jpeg)
    set(TIFF_LIBRARY_RELEASE ${wxWidgets_LIB_DIR}/wxtiff.lib)
    set(TIFF_LIBRARY_DEBUG ${wxWidgets_LIB_DIR}/wxtiffd.lib)
    set(PNG_LIBRARY_RELEASE ${wxWidgets_LIB_DIR}/wxpng.lib)
    set(PNG_LIBRARY_DEBUG ${wxWidgets_LIB_DIR}/wxpngd.lib)
    set(JPEG_LIBRARY_RELEASE ${wxWidgets_LIB_DIR}/wxjpeg.lib)
    set(JPEG_LIBRARY_DEBUG ${wxWidgets_LIB_DIR}/wxjpegd.lib)
elseif(APPLE)
    set(TIFF_INCLUDE_DIR "${wxWidgets_ROOT_DIR}/src/tiff/libtiff")
    set(PNG_PNG_INCLUDE_DIR "${wxWidgets_ROOT_DIR}/src/png")
    set(JPEG_INCLUDE_DIR "${wxWidgets_ROOT_DIR}/src/jpeg")
    # TIFF
    file(GLOB TIFF_LIBRARIES "${wxWidgets_LIB_DIR}/libwxtiff-*.a")
    list(GET TIFF_LIBRARIES 0 TIFF_LIBRARY)
    set(TIFF_LIBRARY_RELEASE "${TIFF_LIBRARY}")
    set(TIFF_LIBRARY_DEBUG "${TIFF_LIBRARY}")
    # PNG
    file(GLOB PNG_LIBRARIES "${wxWidgets_LIB_DIR}/libwxpng-*.a")
    list(GET PNG_LIBRARIES 0 PNG_LIBRARY)
    set(PNG_LIBRARY_RELEASE "${PNG_LIBRARY}")
    set(PNG_LIBRARY_DEBUG "${PNG_LIBRARY}")
    # JPEG
    file(GLOB JPEG_LIBRARIES "${wxWidgets_LIB_DIR}/libwxjpeg-*.a")
    list(GET JPEG_LIBRARIES 0 JPEG_LIBRARY)
    set(JPEG_LIBRARY_RELEASE "${JPEG_LIBRARY}")
    set(JPEG_LIBRARY_DEBUG "${JPEG_LIBRARY}")
endif()
find_package(TIFF REQUIRED)
find_package(PNG REQUIRED)
find_package(JPEG REQUIRED)
if(WIN32)
    set(Tiff_DIR ${wxWidgets_ROOT_DIR}/src/tiff/libtiff)
    set(TIFF_INCLUDE_DIR ${wxWidgets_ROOT_DIR}/src/tiff/libtiff)
endif()

# Boost
# Try legacy standalone Boost first
file(GLOB BOOST_DIR_CANDIDATES "${PARENT_DIR}/boost*")

if(BOOST_DIR_CANDIDATES)
    list(GET BOOST_DIR_CANDIDATES 0 BOOST_DIR)
    set(Boost_INCLUDE_DIR "${BOOST_DIR}")

    message(STATUS "Using standalone Boost at: ${BOOST_DIR}")

    # Legacy behavior: static Boost
    set(Boost_USE_STATIC_LIBS       ON)
    set(Boost_USE_MULTITHREADED     ON)
    set(Boost_USE_STATIC_RUNTIME    OFF)

    # Help CMake find the locally built Boost libraries
    set(BOOST_ROOT "${BOOST_DIR}")
    set(BOOST_INCLUDEDIR "${BOOST_DIR}")
    set(BOOST_LIBRARYDIR "${BOOST_DIR}/stage/lib")

    find_package(Boost REQUIRED COMPONENTS filesystem locale graph)

else()
    # No local Boost found
    if(UNIX AND NOT APPLE)
        message(STATUS "Using system Boost (Linux fallback)")

        # On Linux, system Boost is almost always shared
        set(Boost_USE_STATIC_LIBS       OFF)
        set(Boost_USE_MULTITHREADED     ON)
        set(Boost_USE_STATIC_RUNTIME    OFF)

        find_package(Boost REQUIRED COMPONENTS filesystem locale graph)
    else()
        message(FATAL_ERROR "Standalone Boost not found and no system fallback enabled on this platform")
    endif()
endif()

# bzip2
if(NOT WIN32)
    # Try legacy standalone bzip2 first
    file(GLOB BZIP2_DIR_CANDIDATES "${PARENT_DIR}/bzip2*")

    if(BZIP2_DIR_CANDIDATES)
        list(GET BZIP2_DIR_CANDIDATES 0 BZIP2_ROOT)

        find_path(BZIP2_INCLUDE_DIR
            NAMES bzlib.h
            PATHS "${BZIP2_ROOT}"
            PATH_SUFFIXES include
            NO_DEFAULT_PATH)

        find_library(BZIP2_LIBRARY
            NAMES bz2 bz2_static
            PATHS "${BZIP2_ROOT}/build"
            NO_DEFAULT_PATH)

        if(BZIP2_INCLUDE_DIR AND BZIP2_LIBRARY)
            set(BZIP2_FOUND TRUE)
            message(STATUS "Using standalone bzip2 at: ${BZIP2_ROOT}")
        endif()
    endif()

    # Linux fallback: system bzip2
    if(NOT BZIP2_FOUND)
        find_package(BZip2 REQUIRED)
        message(STATUS "Using system bzip2 (Linux fallback)")
    endif()
endif()

# dlib
# Windows-specific BLAS / CUDA setup
if(WIN32)
    file(GLOB BLAS_DIRS "${PARENT_DIR}/OpenBLAS*")
    list(GET BLAS_DIRS 0 BLAS_DIRS)
    set(OpenBLAS_DIR "${BLAS_DIRS}/build")
    set(OpenBLAS_LIB_DIR "${BLAS_DIRS}/build/lib")
    set(BLAS_openblas_LIBRARY "${BLAS_DIRS}/build/lib/RELEASE/openblas.lib")

    set(CUDNN_ROOT_DIR $ENV{CUDNN_PATH})
    message(STATUS "CUDNN_ROOT_DIR=${CUDNN_ROOT_DIR}")

    set(cudnn "${CUDNN_ROOT_DIR}/lib/12.5/x64/cudnn.lib")
    set(cudnn_include "${CUDNN_ROOT_DIR}/include/12.5/")
endif()

# Try legacy standalone dlib first
file(GLOB DLIB_DIR_CANDIDATES "${PARENT_DIR}/dlib*")

if(DLIB_DIR_CANDIDATES)
    list(GET DLIB_DIR_CANDIDATES 0 DLIB_DIR)

    message(STATUS "Using standalone dlib at: ${DLIB_DIR}")

    set(DLIB_USE_BLAS ON)
    set(DLIB_USE_CUDA OFF)

    add_subdirectory(${DLIB_DIR} dlib_build)

    set(DLIB_FOUND TRUE)

else()
    # Linux fallback: system dlib
    if(UNIX AND NOT APPLE)
        find_package(dlib REQUIRED)
        message(STATUS "Using system dlib (Linux fallback)")
    else()
        message(FATAL_ERROR "Standalone dlib not found and no system fallback enabled on this platform")
    endif()
endif()

# OpenCV
# Depends on Eigen
file(GLOB EIGEN_DIR_CANDIDATES "${PARENT_DIR}/eigen*")

if(EIGEN_DIR_CANDIDATES)
    list(GET EIGEN_DIR_CANDIDATES 0 EIGEN_ROOT)
    set(EIGEN_INCLUDE_DIR "${EIGEN_ROOT}")
    message(STATUS "Using standalone Eigen at: ${EIGEN_ROOT}")

    add_library(Eigen3::Eigen INTERFACE IMPORTED)
    target_include_directories(Eigen3::Eigen INTERFACE "${EIGEN_ROOT}")
else()
    # Linux fallback: system Eigen
    if(UNIX AND NOT APPLE)
        message(STATUS "Using system Eigen (Linux fallback)")
        find_package(Eigen3 REQUIRED)
    else()
        message(FATAL_ERROR
            "Standalone Eigen not found and no system fallback enabled on this platform")
    endif()
endif()

# -------------------------------
# OpenCV
# -------------------------------

file(GLOB OPENCV_DIR_CANDIDATES "${PARENT_DIR}/opencv*")

if(OPENCV_DIR_CANDIDATES)

    list(GET OPENCV_DIR_CANDIDATES 0 OPENCV_ROOT)
    set(OpenCV_DIR "${OPENCV_ROOT}/build")

    message(STATUS "Using standalone OpenCV at: ${OPENCV_ROOT}")

    # Find OpenCV first without components
    find_package(OpenCV REQUIRED)

else()

    if(UNIX AND NOT APPLE)
        message(STATUS "Using system OpenCV (Linux fallback)")

        find_package(OpenCV REQUIRED)

    else()
        message(FATAL_ERROR
            "Standalone OpenCV not found and no system fallback enabled on this platform")
    endif()

endif()

# OpenCV 4.x vs 5.x
if(OpenCV_VERSION VERSION_LESS 5.0)

    message(STATUS "Configuring for OpenCV 4.x")

    find_package(OpenCV REQUIRED COMPONENTS
        core
        calib3d
    )

else()

    message(STATUS "Configuring for OpenCV 5.x")

    find_package(OpenCV REQUIRED COMPONENTS
        core
        calib
        geometry
    )

endif()

if(OpenCV_FOUND)
    message(STATUS "OpenCV version: ${OpenCV_VERSION}")
    message(STATUS "OpenCV include dirs: ${OpenCV_INCLUDE_DIRS}")
endif()


#python
find_package(Python3 COMPONENTS Interpreter Development REQUIRED)
if (PYTHON3_FOUND)
  message (STATUS "Python3_INCLUDE_DIRS=${Python3_INCLUDE_DIRS}")
endif()

#hdf5
# Try standalone HDF5 first (Windows / macOS)
file(GLOB HDF5_DIR_CANDIDATES "${PARENT_DIR}/hdf5*")
if(HDF5_DIR_CANDIDATES)
    list(GET HDF5_DIR_CANDIDATES 0 HDF5_ROOT)

    set(HDF5_USE_STATIC_LIBRARIES ON)
    set(HDF5_INCLUDE_DIRS "${HDF5_ROOT}/src")
    set(HDF5_C_INCLUDE_DIR "${HDF5_ROOT}/build/src")

    if(WIN32)
        set(HDF5_hdf5_LIBRARY_DEBUG   "${HDF5_ROOT}/build/bin/Debug/libhdf5.lib")
        set(HDF5_hdf5_LIBRARY_RELEASE "${HDF5_ROOT}/build/bin/Release/libhdf5.lib")
    else()
        set(HDF5_hdf5_LIBRARY_DEBUG   "${HDF5_ROOT}/build/bin/libhdf5.a")
        set(HDF5_hdf5_LIBRARY_RELEASE "${HDF5_ROOT}/build/bin/libhdf5.a")
    endif()

    find_package(HDF5 REQUIRED)

    set(HDF5_INCLUDE_PATHS
        ${HDF5_INCLUDE_DIRS}
        "${HDF5_ROOT}/src/H5FDsubfiling"
        ${HDF5_C_INCLUDE_DIR}
    )

else()
    # Linux fallback: system HDF5
    message(STATUS "Using system HDF5 (Linux fallback)")
    find_package(HDF5 REQUIRED COMPONENTS C CXX)
endif()

# ------------------------------------------------------------
# Java / JNI configuration (Linux, macOS, Windows)
# ------------------------------------------------------------

# User override (visible in CMake GUI)
set(JAVA_HOME "" CACHE PATH "Path to Java JDK root (optional override)")

# Require at least Java 17
set(_JAVA_MIN_VERSION 17)

# ------------------------------------------------------------
# Step 1: Respect user or environment
# ------------------------------------------------------------

# If user didn't set JAVA_HOME, try environment
if(NOT JAVA_HOME AND DEFINED ENV{JAVA_HOME})
  set(JAVA_HOME "$ENV{JAVA_HOME}")
endif()

# If JAVA_HOME exists, help CMake
if(JAVA_HOME)
  message(STATUS "Using JAVA_HOME: ${JAVA_HOME}")
  list(PREPEND CMAKE_PREFIX_PATH "${JAVA_HOME}")
  set(ENV{JAVA_HOME} "${JAVA_HOME}")
endif()

# ------------------------------------------------------------
# Step 2: Find Java (auto-detect preferred JDK)
# ------------------------------------------------------------

find_package(Java ${_JAVA_MIN_VERSION} REQUIRED COMPONENTS Runtime Development)

# If JAVA_HOME was not provided, infer it from detected Java
if(NOT JAVA_HOME)
  if(Java_JAVA_EXECUTABLE)
    get_filename_component(_JAVA_BIN_DIR "${Java_JAVA_EXECUTABLE}" DIRECTORY)
    get_filename_component(_JAVA_HOME_AUTO "${_JAVA_BIN_DIR}/.." ABSOLUTE)

    set(JAVA_HOME "${_JAVA_HOME_AUTO}" CACHE PATH "Path to Java JDK root" FORCE)
    set(ENV{JAVA_HOME} "${JAVA_HOME}")

    message(STATUS "Auto-detected JAVA_HOME: ${JAVA_HOME}")
  else()
    message(FATAL_ERROR "Java found but JAVA_HOME could not be inferred")
  endif()
endif()

# ------------------------------------------------------------
# Step 3: Find JNI (depends on Java)
# ------------------------------------------------------------

find_package(JNI REQUIRED)

# ------------------------------------------------------------
# Step 4: Diagnostics
# ------------------------------------------------------------

message(STATUS "Java executable : ${Java_JAVA_EXECUTABLE}")
message(STATUS "Java version    : ${Java_VERSION}")
message(STATUS "JAVA_HOME       : ${JAVA_HOME}")

if(JNI_FOUND)
  message(STATUS "JNI include dirs: ${JNI_INCLUDE_DIRS}")
  message(STATUS "JNI libraries   : ${JNI_LIBRARIES}")
else()
  message(FATAL_ERROR "JNI not found but required")
endif()

# ffmpeg
# Try legacy standalone FFmpeg first
file(GLOB FFMPEG_DIR_CANDIDATES "${PARENT_DIR}/FFmpeg*")

if(FFMPEG_DIR_CANDIDATES)
    list(GET FFMPEG_DIR_CANDIDATES 0 FFMPEG_ROOT)
    set(FFMPEG_INCLUDE_DIR "${FFMPEG_ROOT}")

    message(STATUS "Using standalone FFmpeg at: ${FFMPEG_ROOT}")

    find_library(AVCODEC_LIBRARY avcodec HINTS "${FFMPEG_ROOT}/libavcodec")
    find_library(AVFORMAT_LIBRARY avformat HINTS "${FFMPEG_ROOT}/libavformat")
    find_library(AVUTIL_LIBRARY   avutil   HINTS "${FFMPEG_ROOT}/libavutil")
    find_library(SWSCALE_LIBRARY  swscale  HINTS "${FFMPEG_ROOT}/libswscale")
    find_library(SWRESAMPLE_LIBRARY swresample HINTS "${FFMPEG_ROOT}/libswresample")

    set(FFMPEG_LIBRARIES
        ${AVCODEC_LIBRARY}
        ${AVFORMAT_LIBRARY}
        ${AVUTIL_LIBRARY}
        ${SWSCALE_LIBRARY}
        ${SWRESAMPLE_LIBRARY})

    if(WIN32)
        set(X26x_RELEASE_LIBRARIES
            ${FFMPEG_ROOT}/depends/lib/libx264.lib
            ${FFMPEG_ROOT}/depends/lib/libx265.lib)
        set(X26x_DEBUG_LIBRARIES
            ${FFMPEG_ROOT}/depends/lib/libx264.lib
            ${FFMPEG_ROOT}/depends/lib/libx265d.lib)

        list(APPEND FFMPEG_LIBRARIES
            $<$<CONFIG:Debug>:${X26x_DEBUG_LIBRARIES}>
            $<$<CONFIG:Release>:${X26x_RELEASE_LIBRARIES}>
            mfplat.lib
            mfuuid.lib
            strmiids.lib
            bcrypt.lib
        )
    elseif(APPLE)
        find_library(X264_LIBRARY x264 HINTS "${FFMPEG_ROOT}/depends/lib")
        find_library(X265_LIBRARY x265 HINTS "${FFMPEG_ROOT}/depends/lib")
        list(APPEND FFMPEG_LIBRARIES ${X264_LIBRARY} ${X265_LIBRARY})
    endif()

    set(FFMPEG_FOUND TRUE)

else()
    # Linux fallback: system FFmpeg via pkg-config
    if(UNIX AND NOT APPLE)
        message(STATUS "Using system FFmpeg (Linux fallback)")

        find_package(PkgConfig REQUIRED)

        pkg_check_modules(AVCODEC     REQUIRED libavcodec)
        pkg_check_modules(AVFORMAT    REQUIRED libavformat)
        pkg_check_modules(AVUTIL      REQUIRED libavutil)
        pkg_check_modules(SWSCALE     REQUIRED libswscale)
        pkg_check_modules(SWRESAMPLE  REQUIRED libswresample)

        set(FFMPEG_INCLUDE_DIR
            ${AVCODEC_INCLUDE_DIRS}
            ${AVFORMAT_INCLUDE_DIRS}
            ${AVUTIL_INCLUDE_DIRS}
            ${SWSCALE_INCLUDE_DIRS}
            ${SWRESAMPLE_INCLUDE_DIRS})

        set(FFMPEG_LIBRARIES
            ${AVCODEC_LIBRARIES}
            ${AVFORMAT_LIBRARIES}
            ${AVUTIL_LIBRARIES}
            ${SWSCALE_LIBRARIES}
            ${SWRESAMPLE_LIBRARIES})

        set(FFMPEG_FOUND TRUE)
    else()
        message(FATAL_ERROR "Standalone FFmpeg not found and no system fallback enabled on this platform")
    endif()
endif()

# freetype
# Try legacy standalone FreeType first
file(GLOB FREETYPE_DIR_CANDIDATES "${PARENT_DIR}/freetype*")

if(FREETYPE_DIR_CANDIDATES)
    list(GET FREETYPE_DIR_CANDIDATES 0 FREETYPE_ROOT)

    message(STATUS "Using standalone FreeType at: ${FREETYPE_ROOT}")

    set(FREETYPE_INCLUDE_DIRS "${FREETYPE_ROOT}/include")

    if(WIN32)
        set(FREETYPE_LIBRARY_RELEASE "${FREETYPE_ROOT}/build/Release/freetype.lib")
        set(FREETYPE_LIBRARY_DEBUG   "${FREETYPE_ROOT}/build/Debug/freetyped.lib")
    else()
        # macOS / Linux legacy static build
        set(FREETYPE_LIBRARY_RELEASE "${FREETYPE_ROOT}/build/libfreetype.a")
        set(FREETYPE_LIBRARY_DEBUG   "${FREETYPE_ROOT}/build/libfreetype.a")
    endif()

    find_package(Freetype REQUIRED)
    #set(FREETYPE_FOUND TRUE)

else()
    # Linux fallback: system FreeType
    if(UNIX AND NOT APPLE)
        message(STATUS "Using system FreeType (Linux fallback)")
        find_package(Freetype REQUIRED)
    else()
        message(FATAL_ERROR "Standalone FreeType not found and no system fallback enabled on this platform")
    endif()
endif()

# glm
# Try legacy standalone GLM first (header-only)
file(GLOB GLM_DIR_CANDIDATES "${PARENT_DIR}/glm*")

if(GLM_DIR_CANDIDATES)
    list(GET GLM_DIR_CANDIDATES 0 GLM_ROOT)

    message(STATUS "Using standalone GLM at: ${GLM_ROOT}")

    set(GLM_INCLUDE_DIR "${GLM_ROOT}")
    set(GLM_FOUND TRUE)

else()
    # Linux fallback: system GLM
    if(UNIX AND NOT APPLE)
        message(STATUS "Using system GLM (Linux fallback)")
        find_package(glm REQUIRED)
        set(GLM_FOUND TRUE)
    else()
        message(FATAL_ERROR "Standalone GLM not found and no system fallback enabled on this platform")
    endif()
endif()
add_definitions(-DGLM_FORCE_RADIANS=1)

# BridgeRuntime
set(BRIDGE_RUNTIME_PATHS "${FluoRender_SOURCE_DIR}/FluoRender/BridgeRuntime")

# nd2
if(WIN32)
  add_compile_options(/wd4099)
  set(ND2_PATHS "${FluoRender_SOURCE_DIR}/FluoRender/nd2/Win64/include")
  # Define the base path to your ND2 SDK libs
  set(ND2_LIB_DIR "${FluoRender_SOURCE_DIR}/FluoRender/nd2/Win64/lib")
  
  # Create a variable that resolves to the correct .lib file based on configuration
  set(ND2_LIBRARIES
      $<$<CONFIG:Debug>:
          ${ND2_LIB_DIR}/nd2readsdk-staticd.lib;
          ${ND2_LIB_DIR}/limfile-staticd.lib
      >
      $<$<NOT:$<CONFIG:Debug>>:
          ${ND2_LIB_DIR}/nd2readsdk-static.lib;
          ${ND2_LIB_DIR}/limfile-static.lib
      >
  )
elseif(APPLE)
  # Detect architecture: x86_64 or arm64
  if(CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64")
    set(NIKON_ARCH "arm64")
  else()
    set(NIKON_ARCH "x86_64")
  endif()

  # Construct paths based on detected architecture
  set(ND2_LIB_DIR "${FluoRender_SOURCE_DIR}/FluoRender/nd2/MacOS/${NIKON_ARCH}/lib")
  set(ND2_INCLUDE_DIR "${FluoRender_SOURCE_DIR}/FluoRender/nd2/macOS/${NIKON_ARCH}/include")

  file(GLOB ND2_LIBRARIES "${ND2_LIB_DIR}/*.a")
  set(ND2_PATHS "${ND2_INCLUDE_DIR}")
endif()

# OpenCL
if(APPLE)
    find_library(OpenCL_LIBRARY OpenCL)
    set(OpenCL_INCLUDE_DIRS "/System/Library/Frameworks/OpenCL.framework/Headers")
    set(OpenCL_LIBRARIES ${OpenCL_LIBRARY})
else()
    find_package(OpenCL REQUIRED)
endif()
add_definitions(-DCL_TARGET_OPENCL_VERSION=300)

# OpenJpeg
# Try legacy standalone OpenJPEG first
file(GLOB OPENJPEG_DIR_CANDIDATES "${PARENT_DIR}/openjpeg*")

if(OPENJPEG_DIR_CANDIDATES)
    list(GET OPENJPEG_DIR_CANDIDATES 0 OPENJPEG_ROOT)

    message(STATUS "Using standalone OpenJPEG at: ${OPENJPEG_ROOT}")

    if(WIN32)
        file(GLOB OPENJPEG_RELEASE_LIBRARIES
            ${OPENJPEG_ROOT}/build/bin/Release/*.lib)
        file(GLOB OPENJPEG_DEBUG_LIBRARIES
            ${OPENJPEG_ROOT}/build/bin/Debug/*.lib)

        set(OpenJpeg_LIBRARIES
            $<$<CONFIG:Debug>:${OPENJPEG_DEBUG_LIBRARIES}>
            $<$<NOT:$<CONFIG:Debug>>:${OPENJPEG_RELEASE_LIBRARIES}>
        )
    elseif(APPLE)
        file(GLOB OpenJpeg_LIBRARIES
            "${OPENJPEG_ROOT}/build/bin/*.a")
    else()
        file(GLOB OpenJpeg_LIBRARIES
            "${OPENJPEG_ROOT}/build/bin/*.a")
    endif()

    set(OPENJPEG_INCLUDE_DIRS
        "${OPENJPEG_ROOT}/src/lib/openjp2"
        "${OPENJPEG_ROOT}/build/src/lib/openjp2")

    add_definitions(-DOPJ_STATIC)
    set(OPENJPEG_FOUND TRUE)

else()
    # Linux fallback: system OpenJPEG
    if(UNIX AND NOT APPLE)
        message(STATUS "Using system OpenJPEG (Linux fallback)")

        find_package(OpenJPEG REQUIRED)

        # Imported target provided by Ubuntu
        set(OPENJPEG_FOUND TRUE)
    else()
        message(FATAL_ERROR "Standalone OpenJPEG not found and no system fallback enabled on this platform")
    endif()
endif()

# OpenVR
# Try standalone OpenVR SDK (required for build)
file(GLOB OPENVR_DIR_CANDIDATES "${PARENT_DIR}/openvr*")

if(OPENVR_DIR_CANDIDATES)
    list(GET OPENVR_DIR_CANDIDATES 0 OPENVR_ROOT)

    message(STATUS "Using OpenVR SDK at: ${OPENVR_ROOT}")

    if(WIN32)
        file(GLOB OpenVR_LIBRARIES
            ${OPENVR_ROOT}/lib/win64/openvr_api.lib)
    elseif(APPLE)
        file(GLOB OpenVR_LIBRARIES
            ${OPENVR_ROOT}/bin/osx64/libopenvr_api.a)
    else()
        # Linux: SDK static lib, runtime comes from SteamVR
        file(GLOB OpenVR_LIBRARIES
            ${OPENVR_ROOT}/bin/linux64/libopenvr_api.a)
    endif()

    set(OPENVR_INCLUDE_DIR "${OPENVR_ROOT}/headers")
    set(OPENVR_FOUND TRUE)

else()
    message(STATUS "OpenVR SDK not found; OpenVR support disabled")
    set(OPENVR_FOUND FALSE)
endif()

# OpenXR
# Try standalone OpenXR SDK first
file(GLOB OPENXR_DIR_CANDIDATES "${PARENT_DIR}/OpenXR-SDK*")

if(OPENXR_DIR_CANDIDATES)
    list(GET OPENXR_DIR_CANDIDATES 0 OPENXR_ROOT)
    set(OPENXR_INCLUDE_DIR "${OPENXR_ROOT}/include")

    message(STATUS "Using standalone OpenXR SDK at: ${OPENXR_ROOT}")

    if(WIN32)
        #d3d11 dependencies
        set(OPENXR_INCLUDE_DIR "${OPENXR_INCLUDE_DIR};${CMAKE_BINARY_DIR}/packages/Microsoft.Holographic.Remoting.OpenXr.2.9.4/build/native/include")
        file(GLOB OpenXR_RELEASE_LIBRARIES ${OPENXR_ROOT}/build/src/loader/Release/*.lib)
        file(GLOB OpenXR_DEBUG_LIBRARIES ${OPENXR_ROOT}/build/src/loader/Debug/*.lib)
        set(OpenXR_LIBRARIES $<$<CONFIG:Release>:${OpenXR_RELEASE_LIBRARIES} d3d11.lib dxgi.lib> $<$<CONFIG:Debug>:${OpenXR_DEBUG_LIBRARIES} d3d11.lib dxgi.lib>)
        add_definitions(-DXR_USE_PLATFORM_WIN32)
        add_definitions(-DXR_USE_GRAPHICS_API_OPENGL)
        add_definitions(-DXR_USE_GRAPHICS_API_D3D11)
        add_definitions(-DXR_EXTENSION_PROTOTYPES)

        # nuget
	    # Convert to absolute path
	    get_filename_component(ABS_NUGET_EXECUTABLE "${FluoRender_SOURCE_DIR}/NuGet/nuget.exe" ABSOLUTE)
	    set(NUGET_EXECUTABLE ${ABS_NUGET_EXECUTABLE})
	    message(STATUS "NuGet executable path: ${NUGET_EXECUTABLE}")

        # Find the NuGet executable
        find_program(NUGET_COMMAND NAMES nuget PATHS "${FluoRender_SOURCE_DIR}/NuGet")

        # Ensure the NuGet executable was found
        if(NOT NUGET_COMMAND)
            message(FATAL_ERROR "NuGet executable not found. Please specify the correct path.")
        endif()

        # Specify the NuGet package and version
        set(NUGET_PACKAGE Microsoft.Holographic.Remoting.OpenXr)
        set(NUGET_VERSION 2.9.4)

        # Download and install the NuGet package
        execute_process(
            COMMAND ${NUGET_COMMAND} install ${NUGET_PACKAGE} -Version ${NUGET_VERSION} -OutputDirectory ${CMAKE_BINARY_DIR}/packages
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        )
    elseif(APPLE)
        set(OpenXR_LIBRARIES
            ${OPENXR_ROOT}/build/src/loader/libopenxr_loader.a)

        add_definitions(-DXR_USE_PLATFORM_MACOS)
        add_definitions(-DXR_USE_GRAPHICS_API_OPENGL)
        add_definitions(-DXR_EXTENSION_PROTOTYPES)

    else()
        # Linux using standalone SDK (rare, but allowed)
        set(OpenXR_LIBRARIES
            ${OPENXR_ROOT}/build/src/loader/libopenxr_loader.a)

        add_definitions(-DXR_USE_PLATFORM_XLIB)
        add_definitions(-DXR_USE_GRAPHICS_API_OPENGL)
        add_definitions(-DXR_EXTENSION_PROTOTYPES)
    endif()

    set(OPENXR_FOUND TRUE)

else()
    # Linux fallback: system OpenXR
    if(UNIX AND NOT APPLE)
        message(STATUS "Using system OpenXR (Linux fallback)")

        find_package(OpenXR REQUIRED)

        set(OPENXR_FOUND TRUE)
    else()
        message(STATUS "OpenXR SDK not found; OpenXR support disabled")
        set(OPENXR_FOUND FALSE)
    endif()
endif()

# teem
# Try legacy standalone Teem first
file(GLOB TEEM_DIR_CANDIDATES "${PARENT_DIR}/teem*")

if(TEEM_DIR_CANDIDATES)
    list(GET TEEM_DIR_CANDIDATES 0 TEEM_ROOT)

    message(STATUS "Using standalone Teem at: ${TEEM_ROOT}")

    # Point to the build tree where TeemConfig.cmake was generated
    set(Teem_DIR "${TEEM_ROOT}/build")
    find_package(Teem REQUIRED CONFIG)

    set(TEEM_LIBRARIES Teem::teem)

    set(TEEM_INCLUDE_DIRS
        "${TEEM_ROOT}/src"
        "${TEEM_ROOT}/src/nrrd"
        "${TEEM_ROOT}/src/teem"
        "${Teem_DIR}/include"
    )

    add_definitions(-DTEEM_STATIC=1)
    add_definitions(-DTEEM_DIO=0)
    add_definitions(-DTEEM_ENDIAN=1234)
    add_definitions(-DTEEM_QNANHIBIT=1)
    add_definitions(-DTEEM_ZLIB=1)
    add_definitions(-DTEEM_32BIT=0)

    set(TEEM_FOUND TRUE)

else()
    # Linux fallback: system Teem
    if(UNIX AND NOT APPLE)
        message(STATUS "Using system Teem (Linux fallback)")

        # Try to load TeemConfig.cmake if it exists
        find_package(Teem QUIET CONFIG)

        # --- Robust Linux include detection ---
        # Find nrrd.h manually because TeemConfig.cmake is unreliable on Linux
        find_path(TEEM_INCLUDE_DIR
            NAMES nrrd.h
            PATH_SUFFIXES teem
            PATHS /usr/include /usr/local/include
        )

        if(NOT TEEM_INCLUDE_DIR)
            message(FATAL_ERROR "Could not find Teem headers (nrrd.h). Install libteem-dev.")
        endif()

        # Find the Teem library
        find_library(TEEM_LIBRARY
            NAMES teem
            PATHS /usr/lib /usr/local/lib
        )

        if(NOT TEEM_LIBRARY)
            message(FATAL_ERROR "Could not find Teem library (libteem). Install libteem-dev.")
        endif()

        set(TEEM_INCLUDE_DIRS ${TEEM_INCLUDE_DIR})
        set(TEEM_LIBRARIES ${TEEM_LIBRARY})
        set(TEEM_FOUND TRUE)

    else()
        message(FATAL_ERROR "Standalone Teem not found and no system fallback enabled on this platform")
    endif()
endif()

# Tester
if(BUILD_TESTER)
  file(GLOB tester_hdr FluoRender/Tester/*.h)
  file(GLOB tester_src FluoRender/Tester/*.cpp)
endif()

# Wacom
if(WIN32)
    file(GLOB wac_src FluoRender/FluoRender/WacomUtils/*.cpp)
    file(GLOB wac_hdr FluoRender/FluoRender/WacomUtils/*.h)
    add_library(WACOMUTILS_LIB STATIC
      ${wac_src} ${wac_hdr})
    set(WACOM_PATHS "${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/WacomUtils/Include"
      "${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/WacomUtils")
    target_include_directories(WACOMUTILS_LIB PRIVATE
      ${WACOM_PATHS})
endif()

# XInput
if(WIN32 AND USE_XINPUT)
	file(GLOB xip_src FluoRender/FluoRender/XInput/*.cpp)
	file(GLOB xip_hdr FluoRender/FluoRender/XInput/*.h)
	add_library(XINPUT_LIB STATIC
		${xip_src} ${xip_hdr})
	set(XINPUT_PATHS "${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/XInput")
    target_include_directories(XINPUT_LIB PRIVATE
      ${XINPUT_PATHS})
    target_link_libraries(XINPUT_LIB PRIVATE
        XInput.lib)
endif()

include_directories(
    ${CMAKE_CURRENT_BINARY_DIR}/Generated
)
# Main
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender)
file(GLOB src FluoRender/FluoRender/*.cpp)
file(GLOB hdr FluoRender/FluoRender/*.h)
add_library(MAIN_LIB STATIC
  ${src} ${hdr})

# Agent
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Agent)
file(GLOB agent_src FluoRender/FluoRender/Agent/*.cpp)
file(GLOB agent_hdr FluoRender/FluoRender/Agent/*.h)
add_library(AGENT_LIB STATIC
  ${agent_src} ${agent_hdr})

# Animator
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Animator)
file(GLOB ani_src FluoRender/FluoRender/Animator/*.cpp)
file(GLOB ani_hdr FluoRender/FluoRender/Animator/*.h)
add_library(ANIMATOR_LIB STATIC
  ${ani_src} ${ani_hdr})

# Calculate
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Calculate)
file(GLOB calc_src FluoRender/FluoRender/Calculate/*.cpp)
file(GLOB calc_hdr FluoRender/FluoRender/Calculate/*.h)
add_library(CALCULATE_LIB STATIC
  ${calc_src} ${calc_hdr})

# Cluster
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Cluster)
file(GLOB clstr_src FluoRender/FluoRender/Cluster/*.cpp)
file(GLOB clstr_hdr FluoRender/FluoRender/Cluster/*.h)
add_library(CLUSTER_LIB STATIC
  ${clstr_src} ${clstr_hdr})

# Component
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Component)
file(GLOB cmp_src FluoRender/FluoRender/Component/*.cpp)
file(GLOB cmp_hdr FluoRender/FluoRender/Component/*.h)
add_library(COMPONENT_LIB STATIC
  ${cmp_src} ${cmp_hdr})

# Compute
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Compute)
file(GLOB compute_src FluoRender/FluoRender/Compute/*.cpp)
file(GLOB compute_hdr FluoRender/FluoRender/Compute/*.h)
add_library(COMPUTE_LIB STATIC
  ${compute_src} ${compute_hdr})

# Config
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Config)
file(GLOB config_src FluoRender/FluoRender/Config/*.cpp)
file(GLOB config_hdr FluoRender/FluoRender/Config/*.h)
add_library(CONFIG_LIB STATIC
  ${config_src} ${config_hdr})

# Control
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Control)
file(GLOB ctrl_src FluoRender/FluoRender/Control/*.cpp)
file(GLOB ctrl_hdr FluoRender/FluoRender/Control/*.h)
add_library(CONTROL_LIB STATIC
  ${ctrl_src} ${ctrl_hdr})

# Converter
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Converter)
file(GLOB cvt_src FluoRender/FluoRender/Converter/*.cpp)
file(GLOB cvt_hdr FluoRender/FluoRender/Converter/*.h)
add_library(CONVERTER_LIB STATIC
  ${cvt_src} ${cvt_hdr})

# Database
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Database)
file(GLOB dbs_src FluoRender/FluoRender/Database/*.cpp)
file(GLOB dbs_hdr FluoRender/FluoRender/Database/*.h)
add_library(DATABASE_LIB STATIC
  ${dbs_src} ${dbs_hdr})

# Distance
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Distance)
file(GLOB dist_src FluoRender/FluoRender/Distance/*.cpp)
file(GLOB dist_hdr FluoRender/FluoRender/Distance/*.h)
add_library(DISTANCE_LIB STATIC
  ${dist_src} ${dist_hdr})

# File
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/File)
file(GLOB file_src_c FluoRender/FluoRender/File/*.c)
file(GLOB file_src_cpp FluoRender/FluoRender/File/*.cpp)
file(GLOB file_hdr FluoRender/FluoRender/File/*.h)
set(file_src ${file_src_c} ${file_src_cpp})
add_library(FILE_LIB STATIC
  ${file_src} ${file_hdr})

# Filter
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Filter)
file(GLOB fltr_src FluoRender/FluoRender/Filter/*.cpp)
file(GLOB fltr_hdr FluoRender/FluoRender/Filter/*.h)
add_library(FILTER_LIB STATIC
  ${fltr_src} ${fltr_hdr})

# Flui
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Flui)
file(GLOB flui_src FluoRender/FluoRender/Flui/*.cpp)
file(GLOB flui_hdr FluoRender/FluoRender/Flui/*.h)
add_library(FLUI_LIB STATIC
  ${flui_src} ${flui_hdr})

# Format
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Format)
file(GLOB fmt_src FluoRender/FluoRender/Format/*.cpp)
file(GLOB fmt_hdr FluoRender/FluoRender/Format/*.h)
add_library(FORMAT_LIB STATIC
  ${fmt_src} ${fmt_hdr} ${fmt_rsc})

# Global
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Global)
file(GLOB glb_src FluoRender/FluoRender/Global/*.cpp)
file(GLOB glb_hdr FluoRender/FluoRender/Global/*.h)
add_library(GLOBAL_LIB STATIC
  ${glb_src} ${glb_hdr})

# Graphics
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Graphics)
file(GLOB graphics_src FluoRender/FluoRender/Graphics/*.cpp)
file(GLOB graphics_hdr FluoRender/FluoRender/Graphics/*.h)
add_library(GRAPHICS_LIB STATIC
  ${graphics_src} ${graphics_hdr})

# OpenGL backend
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Graphics/OpenGL)
file(GLOB graphics_gl_src FluoRender/FluoRender/Graphics/OpenGL/*.cpp)
file(GLOB graphics_gl_hdr FluoRender/FluoRender/Graphics/OpenGL/*.h)
add_library(GRAPHICS_GL_LIB STATIC
    ${graphics_gl_src} ${graphics_gl_hdr})

# Image
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Image)
file(GLOB img_hdr FluoRender/FluoRender/Image/*.h)
file(GLOB img_src FluoRender/FluoRender/Image/*.cpp)
file(GLOB img_rsc FluoRender/FluoRender/Image/*.xpm)
add_library(IMAGE_LIB STATIC
  ${img_hdr} ${img_src} ${img_rsc})

# LookingGlass
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/LookingGlass)
file(GLOB lgr_src FluoRender/FluoRender/LookingGlass/*.cpp)
file(GLOB lgr_hdr FluoRender/FluoRender/LookingGlass/*.h)
add_library(LOOKINGGLASS_LIB STATIC
  ${lgr_src} ${lgr_hdr})

# Object
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Object)
file(GLOB obj_src FluoRender/FluoRender/Object/*.cpp)
file(GLOB obj_hdr FluoRender/FluoRender/Object/*.hpp)
add_library(OBJECT_LIB STATIC
  ${obj_src} ${obj_hdr})

# OpenXR
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/OpenXR)
file(GLOB oxr_src FluoRender/FluoRender/OpenXR/*.cpp)
file(GLOB oxr_hdr FluoRender/FluoRender/OpenXR/*.h)
add_library(OPENXR_LIB STATIC
  ${oxr_src} ${oxr_hdr})

# Progress
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Progress)
file(GLOB prg_src FluoRender/FluoRender/Progress/*.cpp)
file(GLOB prg_hdr FluoRender/FluoRender/Progress/*.h)
add_library(PROGRESS_LIB STATIC
  ${prg_src} ${prg_hdr})

# Project
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Project)
file(GLOB prj_src FluoRender/FluoRender/Project/*.cpp)
file(GLOB prj_hdr FluoRender/FluoRender/Project/*.h)
add_library(PROJECT_LIB STATIC
  ${prj_src} ${prj_hdr})

# Python
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Python)
file(GLOB pyth_hdr FluoRender/FluoRender/Python/*.h)
file(GLOB pyth_src FluoRender/FluoRender/Python/*.cpp)
add_library(PYTHON_LIB STATIC
  ${pyth_hdr} ${pyth_src})

# Raw
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Raw)
file(GLOB raw_hdr FluoRender/FluoRender/Raw/*.h)
file(GLOB raw_src FluoRender/FluoRender/Raw/*.cpp)
add_library(RAW_LIB STATIC
  ${raw_hdr} ${raw_src})

# Render_Task
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Renderer/Task)
file(GLOB ren_task_hdr FluoRender/FluoRender/Renderer/Task/*.h)
file(GLOB ren_task_src FluoRender/FluoRender/Renderer/Task/*.cpp)
add_library(RENDER_TASK_LIB STATIC
  ${ren_task_hdr} ${ren_task_src})

# Renderer
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Renderer)
file(GLOB renderer_hdr FluoRender/FluoRender/Renderer/*.h)
file(GLOB renderer_src FluoRender/FluoRender/Renderer/*.cpp)
add_library(RENDERER_LIB STATIC
  ${renderer_hdr} ${renderer_src})

# Renderer_Mesh
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Renderer/Mesh)
file(GLOB mesh_renderer_hdr FluoRender/FluoRender/Renderer/Mesh/*.h)
file(GLOB mesh_renderer_src FluoRender/FluoRender/Renderer/Mesh/*.cpp)
add_library(RENDERER_MESH_LIB STATIC
  ${mesh_renderer_hdr} ${mesh_renderer_src})

# Renderer_Volume
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Renderer/Volume)
file(GLOB volume_renderer_hdr FluoRender/FluoRender/Renderer/Volume/*.h)
file(GLOB volume_renderer_src FluoRender/FluoRender/Renderer/Volume/*.cpp)
add_library(RENDERER_VOLUME_LIB STATIC
  ${volume_renderer_hdr} ${volume_renderer_src})

# Scene
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Scene)
file(GLOB scn_src FluoRender/FluoRender/Scene/*.cpp)
file(GLOB scn_hdr FluoRender/FluoRender/Scene/*.h)
add_library(SCENE_LIB STATIC
  ${scn_src} ${scn_hdr})

# Script
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Script)
file(GLOB scr_src FluoRender/FluoRender/Script/*.cpp)
file(GLOB scr_hdr FluoRender/FluoRender/Script/*.h)
add_library(SCRIPT_LIB STATIC
  ${scr_src} ${scr_hdr})

# Selection
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Selection)
file(GLOB sel_src FluoRender/FluoRender/Selection/*.cpp)
file(GLOB sel_hdr FluoRender/FluoRender/Selection/*.h)
add_library(SELECTION_LIB STATIC
  ${sel_src} ${sel_hdr})

# Serialize
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Serialize)
file(GLOB ser_src FluoRender/FluoRender/Serialize/*.cpp)
file(GLOB ser_hdr FluoRender/FluoRender/Serialize/*.h)
add_library(SERIALIZE_LIB STATIC
  ${ser_src} ${ser_hdr})

# Timer
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Timer)
file(GLOB timer_src FluoRender/FluoRender/Timer/*.cpp)
file(GLOB timer_hdr FluoRender/FluoRender/Timer/*.hpp)
add_library(TIMER_LIB STATIC
  ${timer_src} ${timer_hdr})

# Tracking
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Tracking)
file(GLOB trk_src FluoRender/FluoRender/Tracking/*.cpp)
file(GLOB trk_hdr FluoRender/FluoRender/Tracking/*.h)
add_library(TRACKING_LIB STATIC
  ${trk_src} ${trk_hdr})

# Trainer
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Trainer)
file(GLOB trainer_src FluoRender/FluoRender/Trainer/*.cpp)
file(GLOB trainer_hdr FluoRender/FluoRender/Trainer/*.h)
add_library(TRAINER_LIB STATIC
  ${trainer_src} ${trainer_hdr})

# Type
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Type)
file(GLOB typ_src FluoRender/FluoRender/Type/*.cpp)
file(GLOB typ_hdr FluoRender/FluoRender/Type/*.h)
add_library(TYPE_LIB STATIC
  ${typ_src} ${typ_hdr})

# Utility
include_directories(${FluoRender_SOURCE_DIR}/FluoRender/FluoRender/Utility)
file(GLOB utl_src FluoRender/FluoRender/Utility/*.cpp)
file(GLOB utl_hdr FluoRender/FluoRender/Utility/*.h)
file(GLOB utl_rsc FluoRender/FluoRender/Utility/*.natvis)
add_library(UTILITY_LIB STATIC
  ${utl_src} ${utl_hdr} ${utl_rsc})

# include and link
# Main
target_include_directories(MAIN_LIB PRIVATE
  ${GLM_INCLUDE_DIR}
)
target_link_libraries(MAIN_LIB PRIVATE
  ${wxWidgets_LIBRARIES}
)

# Agent
target_include_directories(AGENT_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
  ${GLM_INCLUDE_DIR}
  ${Python3_INCLUDE_DIRS}
)
if (WIN32)
  target_include_directories(AGENT_LIB PRIVATE
    ${WACOM_PATHS}
  )
endif()

# Animator
target_include_directories(ANIMATOR_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
  ${TIFF_INCLUDE_DIR})
if (APPLE)
    target_link_libraries(ANIMATOR_LIB PRIVATE
      ${BZIP2_LIBRARY})
endif()

# Calculate
target_include_directories(CALCULATE_LIB PRIVATE
  ${GLM_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
)

# Cluster
target_include_directories(CLUSTER_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
)

# Component
target_include_directories(COMPONENT_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
)

# Compute
target_include_directories(COMPUTE_LIB PRIVATE
  ${OpenCL_INCLUDE_DIRS}
)
target_link_libraries(COMPUTE_LIB PUBLIC
  glad
)
target_link_libraries(COMPUTE_LIB PRIVATE
  ${OpenCL_LIBRARIES}
)

# Config
target_include_directories(CONFIG_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
)

# Control
target_link_libraries(CONTROL_LIB PRIVATE
  ${wxWidgets_LIBRARIES}
)

# Converter
target_include_directories(CONVERTER_LIB PRIVATE
  ${GLM_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
)

# Database
target_include_directories(DATABASE_LIB PRIVATE
  ${DLIB_DIR}
  ${Boost_INCLUDE_DIR})
target_link_libraries(DATABASE_LIB PUBLIC
    TRAINER_LIB
)

# Distance
target_include_directories(DISTANCE_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
  ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(DISTANCE_LIB PRIVATE
  ${OpenCV_LIBS}
)
target_link_libraries(DISTANCE_LIB PUBLIC
    CALCULATE_LIB
)

# File
target_include_directories(FILE_LIB PRIVATE
  ${Boost_INCLUDE_DIR})

# Filter
target_include_directories(FILTER_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
)

# Flui
target_include_directories(FLUI_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
  ${Python3_INCLUDE_DIRS}
)
if (WIN32)
  target_include_directories(FLUI_LIB PRIVATE
    ${WACOM_PATHS}
  )
endif()
if (WIN32 OR APPLE)
  target_include_directories(FLUI_LIB PRIVATE
    ${JNI_INCLUDE_DIRS}
  )
else()
  target_include_directories(FLUI_LIB PRIVATE
    ${JNI_INCLUDE_DIRS}
    ${JAVA_INCLUDE_PATH}
    ${JAVA_INCLUDE_PATH2}
  )
endif()
target_link_libraries(FLUI_LIB PUBLIC
  glad
)
if(WIN32)
    target_link_libraries(FLUI_LIB PRIVATE
      WACOMUTILS_LIB
    )
endif()
if (WIN32 AND USE_XINPUT)
    target_link_libraries(FLUI_LIB PRIVATE
      XINPUT_LIB
    )
endif()
target_link_libraries(FLUI_LIB PUBLIC
    ANIMATOR_LIB
    CONTROL_LIB
    AGENT_LIB
    COMPUTE_LIB
    CONFIG_LIB
    DISTANCE_LIB
    COMPONENT_LIB
    FILTER_LIB
    DATABASE_LIB
    CALCULATE_LIB
    CONVERTER_LIB
    CLUSTER_LIB
    FORMAT_LIB
)

# Format
target_include_directories(FORMAT_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${FFMPEG_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
  ${JPEG_INCLUDE_DIR}
  ${ND2_PATHS}
  ${OPENJPEG_INCLUDE_DIRS}
  ${PNG_PNG_INCLUDE_DIR}
  ${TEEM_INCLUDE_DIRS}
  ${TIFF_INCLUDE_DIR}
  ${ZLIB_INCLUDE_DIR}
)
if (WIN32 OR APPLE)
  target_include_directories(FORMAT_LIB PRIVATE
    ${JNI_INCLUDE_DIRS}
  )
else()
  target_include_directories(FORMAT_LIB PRIVATE
    ${JNI_INCLUDE_DIRS}
    ${JAVA_INCLUDE_PATH}
    ${JAVA_INCLUDE_PATH2}
  )
endif()
if (APPLE)
    target_link_libraries(FORMAT_LIB PRIVATE
      ${BZIP2_LIBRARY})
endif()
target_link_libraries(FORMAT_LIB PRIVATE
  ${FFMPEG_LIBRARIES}
  ${JPEG_LIBRARIES}
  ${ND2_LIBRARIES}
  ${OpenJpeg_LIBRARIES}
  ${PNG_LIBRARIES}
  ${TEEM_LIBRARIES}
  ${TIFF_LIBRARIES}
  ${ZLIB_LIBRARY}
)

# Global
target_include_directories(GLOBAL_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
  ${OPENXR_INCLUDE_DIR}
  ${Python3_INCLUDE_DIRS}
)
if (WIN32 OR APPLE)
  target_include_directories(GLOBAL_LIB PRIVATE
    ${JNI_INCLUDE_DIRS}
  )
else()
  target_include_directories(GLOBAL_LIB PRIVATE
    ${JNI_INCLUDE_DIRS}
    ${JAVA_INCLUDE_PATH}
    ${JAVA_INCLUDE_PATH2}
  )
endif()
target_link_libraries(GLOBAL_LIB PUBLIC
    FORMAT_LIB
)

# Graphics
target_include_directories(GRAPHICS_LIB PRIVATE
  ${GLM_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
)
target_link_libraries(GRAPHICS_LIB PUBLIC
  glad
)
target_link_libraries(GRAPHICS_LIB PRIVATE
  ${OPENGL_LIBRARIES}
)

# OpenGL backend
target_link_libraries(GRAPHICS_GL_LIB PUBLIC
  glad
)

# Image

# LookingGlass
target_include_directories(LOOKINGGLASS_LIB PRIVATE
  ${GLM_INCLUDE_DIR}
  ${BRIDGE_RUNTIME_PATHS}
)

# Object
target_include_directories(OBJECT_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
)

# OpenXR
target_include_directories(OPENXR_LIB PRIVATE
  ${GLM_INCLUDE_DIR}
  ${OPENVR_INCLUDE_DIR}
  ${OPENXR_INCLUDE_DIR}
)
target_link_libraries(OPENXR_LIB PUBLIC
  glad
)
target_link_libraries(OPENXR_LIB PRIVATE
  ${OpenVR_LIBRARIES}
  ${OpenXR_LIBRARIES}
)

# Progress
target_include_directories(PROGRESS_LIB PRIVATE
  ${GLM_INCLUDE_DIR}
)

# Project
target_include_directories(PROJECT_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
)
target_link_libraries(PROJECT_LIB PUBLIC
    FILE_LIB
)

# Python
target_include_directories(PYTHON_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${Python3_INCLUDE_DIRS}
)
if (WIN32 OR APPLE)
  target_include_directories(PYTHON_LIB PRIVATE
    ${HDF5_INCLUDE_PATHS}
  )
endif()
target_link_libraries(PYTHON_LIB PRIVATE
  ${HDF5_LIBRARIES}
)

# Raw

# Render Task

# Renderer
target_include_directories(RENDERER_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${FREETYPE_INCLUDE_DIRS}
  ${GLM_INCLUDE_DIR}
)
target_link_libraries(RENDERER_LIB PRIVATE
  ${FREETYPE_LIBRARIES}
)

# Renderer Mesh
target_include_directories(RENDERER_MESH_LIB PRIVATE
  ${GLM_INCLUDE_DIR}
)

# Renderer Volume
target_include_directories(RENDERER_VOLUME_LIB PRIVATE
  ${GLM_INCLUDE_DIR}
)

# Scene
target_include_directories(SCENE_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
)
if (WIN32)
  target_include_directories(SCENE_LIB PRIVATE
    ${WACOM_PATHS}
  )
endif()
if (WIN32 OR APPLE)
  target_include_directories(SCENE_LIB PRIVATE
    ${JNI_INCLUDE_DIRS}
  )
else()
  target_include_directories(SCENE_LIB PRIVATE
    ${JNI_INCLUDE_DIRS}
    ${JAVA_INCLUDE_PATH}
    ${JAVA_INCLUDE_PATH2}
  )
endif()
if (APPLE)
    target_link_libraries(SCENE_LIB PRIVATE
      ${BZIP2_LIBRARY}
    )
endif()
target_link_libraries(SCENE_LIB PUBLIC
    GRAPHICS_LIB
)

# SceneBuilder

# Script
target_include_directories(SCRIPT_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
  ${Python3_INCLUDE_DIRS}
)
if (APPLE)
    target_link_libraries(SCRIPT_LIB PRIVATE
      ${BZIP2_LIBRARY}
    )
endif()
target_link_libraries(SCRIPT_LIB PRIVATE
  ${Python3_LIBRARIES}
)
target_link_libraries(SCRIPT_LIB PUBLIC
    OBJECT_LIB
    SCENE_LIB
)

# Selection
target_include_directories(SELECTION_LIB PRIVATE
  ${GLM_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
)

# Timer
target_include_directories(TIMER_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
)

# Tracking
target_include_directories(TRACKING_LIB PRIVATE
  ${Boost_INCLUDE_DIR}
  ${GLM_INCLUDE_DIR}
  ${OpenCL_INCLUDE_DIRS}
)

# Trainer
target_link_libraries(TRAINER_LIB PRIVATE
  dlib::dlib
  ${Python3_LIBRARIES}
)

# Type

# Utility

# For Apple set the icns file containing icons
IF(APPLE)
  # set how it shows up in the Info.plist file
  SET(MACOSX_BUNDLE_ICON_FILE FluoRender_icon.icns)
  # set where in the bundle to put the icns file
  SET_SOURCE_FILES_PROPERTIES(${CMAKE_CURRENT_SOURCE_DIR}/FluoRender/FluoRender/Image/FluoRender_icon.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  # include the icns file in the target
  SET(src ${src} ${CMAKE_CURRENT_SOURCE_DIR}/FluoRender/FluoRender/Image/FluoRender_icon.icns)
ELSEIF(WIN32)
  SET(icon_rc "${CMAKE_CURRENT_SOURCE_DIR}/FluoRender/FluoRender/Image/FluoRender.rc")
  SET(icns "${CMAKE_CURRENT_SOURCE_DIR}/FluoRender/FluoRender/Image/fluorenderIcon.ico")
  SET(manifest_file "${CMAKE_CURRENT_SOURCE_DIR}/Manifest/fluorender.manifest")
  ADD_DEFINITIONS(-DICON_RC_FILE="${icns}")
  SET(src ${src} ${icon_rc} ${manifest_file})
ENDIF()

# Platform-specific rules
if(APPLE)
  # Minimum macOS version your binary will run on
  set(CMAKE_OSX_DEPLOYMENT_TARGET "13.3")
  
  # C++ standard settings
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  
  # Compiler flags
  add_compile_options(-DWX_PRECOMP)
  
  # --- IMPORTANT: Disable all Xcode signing behavior ---
  # Do NOT let Xcode sign anything. We sign manually after build.
  
  set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO")
  set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO")
  set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual")
  set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "")
  set(CMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "")
  set(CMAKE_XCODE_ATTRIBUTE_OTHER_CODE_SIGN_FLAGS "")
  
  # Hardened Runtime, entitlements, and signing flags are NOT set here.
  # They will be applied manually during the final codesign step.

  # Add macOS frameworks
  set(MACOS_FRAMEWORKS
    "-framework OpenCL"
    "-framework CoreFoundation"
    "-framework CoreVideo"
    "-framework VideoDecodeAcceleration"
    "-framework VideoToolbox"
    "-framework Security"
    "-framework CoreMedia"
  )

  # Add executable with bundle
  add_executable(FluoRender MACOSX_BUNDLE ${src} ${hdr} ${rsc} ${icns})

  # Add OpenGL header defines if not set
  if(NOT OPEN_GL_HEADER_LOC)
    add_definitions(-DOPEN_GL_HEADER_LOC="<OpenGL/gl.h>")
  endif()
  if(NOT OPEN_GLU_HEADER_LOC)
    add_definitions(-DOPEN_GLU_HEADER_LOC="<OpenGL/glu.h>")
  endif()

  add_definitions(-D_DARWIN)

  # Link macOS frameworks
  target_link_libraries(FluoRender PRIVATE ${MACOS_FRAMEWORKS})

elseif(WIN32)
  # Windows-specific definitions
  add_definitions(-DWIN32 -D_WIN32 -DNOMINMAX)

  if(MSVC)
    if(MP_THREADS GREATER 1)
      add_definitions(/MP)
    endif()
    add_definitions(
      -D_CRT_NONSTDC_NO_DEPRECATE
      -D_CRT_SECURE_NO_DEPRECATE
      -Dinline=__inline
      "/wd4273"
      -D_XKEYCHECK_H
    )
    add_compile_options(/EHsc)
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "/INCREMENTAL:NO /OPT:REF /OPT:ICF")
    set(CMAKE_EXE_LINKER_FLAGS_DEBUG "/DEBUG /INCREMENTAL /OPT:NOREF")
  endif()

  add_executable(FluoRender WIN32 ${src} ${hdr} ${rsc} ${icns})

  if(BUILD_TESTER)
    add_executable(Tester ${tester_src} ${tester_hdr})
    target_include_directories(Tester PRIVATE ${FluoRender_SOURCE_DIR}/FluoRender/Tester)
  endif()

elseif(UNIX)
  # Linux or other UNIX-like systems
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC")
  add_executable(FluoRender ${src} ${hdr} ${rsc} ${icns})
  set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -lpthread -ldl")
endif()


target_compile_options(FluoRender PRIVATE "$<$<CONFIG:RELEASE>:${RELEASE_FLAGS}>")
target_compile_options(FluoRender PRIVATE "$<$<CONFIG:DEBUG>:${DEBUG_FLAGS}>")

target_include_directories(FluoRender PRIVATE
  ${GLM_INCLUDE_DIR}
)
# link the libraries
if(WIN32)
  target_link_libraries(FluoRender PRIVATE
    secur32
    crypt32
    ncrypt
  )
elseif(UNIX AND NOT APPLE)
  target_link_libraries(FluoRender PRIVATE
    stdc++fs
  )
endif()

target_link_libraries(FluoRender PRIVATE
    MAIN_LIB
    AGENT_LIB
    ANIMATOR_LIB
    CALCULATE_LIB
    CLUSTER_LIB
    COMPONENT_LIB
    COMPUTE_LIB
    CONFIG_LIB
    CONTROL_LIB
    CONVERTER_LIB
    DATABASE_LIB
    DISTANCE_LIB
    FILE_LIB
    FILTER_LIB
    FLUI_LIB
    FORMAT_LIB
    GLOBAL_LIB
    GRAPHICS_LIB
    GRAPHICS_GL_LIB
    IMAGE_LIB
    LOOKINGGLASS_LIB
    OBJECT_LIB
    OPENXR_LIB
    PROGRESS_LIB
    PROJECT_LIB
    PYTHON_LIB
    RAW_LIB
    RENDER_TASK
    RENDERER_LIB
    RENDERER_MESH_LIB
    RENDERER_VOLUME_LIB
    SCENE_LIB
    SCRIPT_LIB
    SELECTION_LIB
    SERIALIZE_LIB
    TIMER_LIB
    TRACKING_LIB
    TRAINER_LIB
    TYPE_LIB
    UTILITY_LIB
)
if(BUILD_TESTER)
    target_link_libraries(Tester PRIVATE
      ${Boost_LIBRARIES}
      dlib::dlib
      OBJECT_LIB
      TYPE_LIB
      )
endif()

# Compute platform‑correct asset destination
if(APPLE)
    # macOS bundle Resources directory
    set(FLUORENDER_ASSET_DIR
        "$<TARGET_BUNDLE_CONTENT_DIR:FluoRender>/Resources")
else()
    # Windows/Linux: next to the executable
    set(FLUORENDER_ASSET_DIR
        "$<TARGET_FILE_DIR:FluoRender>")
endif()

# copy Java code dir to the binary directory
add_custom_command(TARGET FluoRender POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${FluoRender_SOURCE_DIR}/Java_Code/ImageJ_Reader/target/classes"
  "${FLUORENDER_ASSET_DIR}/Java_Code")
  
# copy openCL examples to the binary directory
add_custom_command(TARGET FluoRender POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${FluoRender_SOURCE_DIR}/CL_code"
  "${FLUORENDER_ASSET_DIR}/CL_code")

# copy database dir to the binary directory
add_custom_command(TARGET FluoRender POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${FluoRender_SOURCE_DIR}/Database"
  "${FLUORENDER_ASSET_DIR}/Database")

# copy font dir to the binary directory
add_custom_command(TARGET FluoRender POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${FluoRender_SOURCE_DIR}/Fonts"
  "${FLUORENDER_ASSET_DIR}/Fonts")

# copy script dir to the binary directory
add_custom_command(TARGET FluoRender POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${FluoRender_SOURCE_DIR}/Scripts"
  "${FLUORENDER_ASSET_DIR}/Scripts")

# copy template dir to the binary directory
add_custom_command(TARGET FluoRender POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${FluoRender_SOURCE_DIR}/Templates"
  "${FLUORENDER_ASSET_DIR}/Templates")

# copy command dir to the binary directory
add_custom_command(TARGET FluoRender POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${FluoRender_SOURCE_DIR}/Commands"
  "${FLUORENDER_ASSET_DIR}/Commands")

# settings files
add_custom_command(TARGET FluoRender POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy
    "${FluoRender_SOURCE_DIR}/Settings/fluorender.xml"
    "${FLUORENDER_ASSET_DIR}/fluorender.xml"
  COMMAND ${CMAKE_COMMAND} -E copy
    "${FluoRender_SOURCE_DIR}/Settings/fluorender.xml"
    "${FLUORENDER_ASSET_DIR}/fluorender_default.xml"
)

# copy data dir to the binary directory
add_custom_command(TARGET FluoRender POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${FluoRender_SOURCE_DIR}/Data"
  "${FLUORENDER_ASSET_DIR}/Data")

# benchmark files
add_custom_command(TARGET FluoRender POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${FluoRender_SOURCE_DIR}/Benchmark"
  "${FLUORENDER_ASSET_DIR}")

# hololens
if(WIN32)
    file(GLOB HOLOLENS_FILES "${FluoRender_SOURCE_DIR}/FluoRender/Hololens/*.*")
    add_custom_command(TARGET FluoRender POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
        ${HOLOLENS_FILES}
        "${FLUORENDER_ASSET_DIR}"
    )
endif()

# openvr
if(WIN32)
add_custom_command(TARGET FluoRender POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy
	"${OPENVR_ROOT}/bin/win64/openvr_api.dll"
    "${FLUORENDER_ASSET_DIR}")
endif()

set_target_properties(FluoRender PROPERTIES
    BUILD_RPATH ""
    INSTALL_RPATH "@executable_path/../Frameworks"
)
