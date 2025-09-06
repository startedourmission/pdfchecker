cmake_minimum_required(VERSION 3.18)
project(pdfchecker LANGUAGES CXX)

# Options
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Find pybind11 via scikit-build-core-provided config if available
find_package(pybind11 CONFIG QUIET)
if(NOT pybind11_FOUND)
  message(STATUS "pybind11 not found via CONFIG, using FetchContent")
  include(FetchContent)
  FetchContent_Declare(
    pybind11
    GIT_REPOSITORY https://github.com/pybind/pybind11.git
    GIT_TAG v2.11.1
  )
  FetchContent_MakeAvailable(pybind11)
endif()

# Optional: detect MuPDF and lcms2 via pkg-config to enable native features
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
  pkg_check_modules(LCMS2 lcms2 QUIET)
  pkg_check_modules(MUPDF mupdf QUIET)
  if(LCMS2_FOUND)
    add_compile_definitions(PDFCHECKER_HAVE_LCMS2)
  endif()
  if(MUPDF_FOUND)
    add_compile_definitions(PDFCHECKER_HAVE_MUPDF)
  endif()
endif()

add_subdirectory(src/engine)
