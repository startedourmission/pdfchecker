set(TARGET_NAME pdfchecker_engine)

file(GLOB ENGINE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
)

pybind11_add_module(${TARGET_NAME} ${ENGINE_SOURCES})
target_include_directories(${TARGET_NAME}
    PRIVATE
      ${CMAKE_SOURCE_DIR}/include
)
target_compile_definitions(${TARGET_NAME}
    PRIVATE PDFCHECKER_VERSION=\"0.0.1\"
)

set_target_properties(${TARGET_NAME} PROPERTIES OUTPUT_NAME "pdfchecker/_engine")

install(TARGETS ${TARGET_NAME}
        LIBRARY DESTINATION pdfchecker
        RUNTIME DESTINATION pdfchecker
        ARCHIVE DESTINATION pdfchecker)

## Local MuPDF detection (headers + prebuilt libs under ./mupdf/build/**)
set(MUPDF_ROOT ${CMAKE_SOURCE_DIR}/mupdf)
if(EXISTS ${MUPDF_ROOT}/include/mupdf/fitz.h)
  file(GLOB_RECURSE MUPDF_LIBS
       ${MUPDF_ROOT}/build/*/libmupdf*.a
       ${MUPDF_ROOT}/build/*/libmupdf*.dylib)
  list(FILTER MUPDF_LIBS INCLUDE REGEX "libmupdf(.*)\.(a|dylib)$")
  list(LENGTH MUPDF_LIBS MUPDF_LIBS_LEN)
  if(MUPDF_LIBS_LEN GREATER 1)
    message(STATUS "MuPDF headers+libs detected in ${MUPDF_ROOT}")
    target_compile_definitions(${TARGET_NAME} PRIVATE PDFCHECKER_HAVE_MUPDF=1)
    target_include_directories(${TARGET_NAME} PRIVATE ${MUPDF_ROOT}/include)
    target_link_libraries(${TARGET_NAME} PRIVATE ${MUPDF_LIBS})
    if(APPLE)
      target_link_libraries(${TARGET_NAME} PRIVATE m)
    endif()
  else()
    message(STATUS "MuPDF headers found but libs not detected; building without MuPDF")
  endif()
endif()
