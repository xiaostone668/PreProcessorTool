cmake_minimum_required(VERSION 3.16)
project(PreProcessorTool VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt (Widgets + OpenGL)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(Qt6_DIR "" CACHE PATH "Qt6 CMake config path (e.g. D:/ProgramFiles/Qt/6.7.3/msvc2022_64/lib/cmake/Qt6)")
if(Qt6_DIR)
  list(APPEND CMAKE_PREFIX_PATH "${Qt6_DIR}")
endif()

find_package(Qt6 6.7 QUIET COMPONENTS Core Widgets OpenGL)
if(NOT Qt6_FOUND)
  message(FATAL_ERROR "Qt6 not found. Please set -DQt6_DIR=.../lib/cmake/Qt6")
endif()

set(QT_LIBS Qt6::Widgets Qt6::OpenGL)

# OpenCASCADE (OCCT)
set(OCC_ROOT "" CACHE PATH "OpenCASCADE/OCCT root (e.g. D:/SDK/opencascade-7.9.3-vc14-64)")
if(NOT OCC_ROOT)
  message(FATAL_ERROR "OCC_ROOT is not set. Please set -DOCC_ROOT=...")
endif()

set(_OCC_LIB_CANDIDATES "${OCC_ROOT}/win64/vc14/lib" "${OCC_ROOT}/lib")
set(OCC_LIB_DIR "" CACHE PATH "OCCT library directory")
foreach(_dir ${_OCC_LIB_CANDIDATES})
  if(EXISTS "${_dir}/TKernel.lib")
    set(OCC_LIB_DIR "${_dir}" CACHE PATH "OCCT library directory" FORCE)
    break()
  endif()
endforeach()
if(NOT OCC_LIB_DIR)
  message(FATAL_ERROR "Cannot find OCCT libs under OCC_ROOT. Tried: ${_OCC_LIB_CANDIDATES}")
endif()

set(OCC_BIN_DIR "${OCC_ROOT}/win64/vc14/bin")
if(NOT EXISTS "${OCC_BIN_DIR}")
  set(OCC_BIN_DIR "${OCC_ROOT}/bin")
endif()

include_directories(
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${OCC_ROOT}/inc
)

# Required OCCT libs (XDE + STEPCAF + viewer + healing)
set(_OCC_LIB_NAMES
  # Foundation / Visualization
  TKernel TKMath TKV3d TKService TKOpenGl
  # Modeling
  TKBRep TKGeomBase TKGeomAlgo TKG3d TKG2d TKTopAlgo TKPrim
  # STEP (DESTEP in OCCT 7.9+)
  TKDESTEP TKDE
  TKXSBase
  # CAF / XDE
  TKCAF TKLCAF TKVCAF TKXCAF
  # Healing
  TKShHealing
)
list(REMOVE_DUPLICATES _OCC_LIB_NAMES)

set(_OCC_LIBS_FOUND)
foreach(_lib ${_OCC_LIB_NAMES})
  find_library(_OCC_${_lib} NAMES ${_lib} PATHS ${OCC_LIB_DIR} NO_DEFAULT_PATH)
  if(_OCC_${_lib})
    list(APPEND _OCC_LIBS_FOUND ${_OCC_${_lib}})
  else()
    message(WARNING "OCCT lib not found: ${_lib} in ${OCC_LIB_DIR}")
  endif()
endforeach()

set(SOURCES
  src/main.cpp
  src/MainWindow.cpp
  src/OccViewWidget.cpp
  src/PreDoc.cpp
  src/StepXdeImporter.cpp
  src/Analyzer.cpp
  src/RunArtifacts.cpp
  src/RepairPipeline.cpp
  src/StepXdeExporter.cpp
)

set(HEADERS
  include/MainWindow.h
  include/OccViewWidget.h
  include/PreDoc.h
  include/StepXdeImporter.h
  include/Analyzer.h
  include/RunArtifacts.h
  include/RepairPipeline.h
  include/StepXdeExporter.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${OCC_ROOT}/inc
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  ${QT_LIBS}
  ${_OCC_LIBS_FOUND}
)

if(WIN32)
  set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE ON)

  # Copy OCCT DLLs near the exe
  if(EXISTS "${OCC_BIN_DIR}")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_directory "${OCC_BIN_DIR}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
      COMMENT "Copying OCCT DLLs from bin")
  endif()
  add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${OCC_LIB_DIR}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
    COMMENT "Copying OCCT DLLs from lib")

  # -----------------------------------------------------------------------
  # Auto-copy common 3rdparty DLLs used by OCCT toolkits (TKService etc.)
  # Keep aligned with existing apps in this repo.
  # -----------------------------------------------------------------------
  set(THIRDPARTY_ROOT "D:/SDK/3rdparty-vc14-64" CACHE PATH "3rdparty root (jemalloc/tbb/freeimage/ffmpeg/etc.)")
  set(_EXTRA_DLLS
    "${THIRDPARTY_ROOT}/openvr-1.14.15-64/bin/win64/openvr_api.dll"
    "${THIRDPARTY_ROOT}/freeimage-3.18.0-x64/bin/FreeImage.dll"
    "${THIRDPARTY_ROOT}/ffmpeg-3.3.4-64/bin/avcodec-57.dll"
    "${THIRDPARTY_ROOT}/ffmpeg-3.3.4-64/bin/avformat-57.dll"
    "${THIRDPARTY_ROOT}/ffmpeg-3.3.4-64/bin/swscale-4.dll"
    "${THIRDPARTY_ROOT}/ffmpeg-3.3.4-64/bin/avutil-55.dll"
    "${THIRDPARTY_ROOT}/tbb-2021.13.0-x64/bin/tbb12.dll"
    "${THIRDPARTY_ROOT}/tbb-2021.13.0-x64/bin/tbbmalloc.dll"
    "${THIRDPARTY_ROOT}/jemalloc-vc14-64/bin/jemalloc.dll"
    "${THIRDPARTY_ROOT}/freetype-2.13.3-x64/bin/freetype.dll"
  )
  foreach(_dll ${_EXTRA_DLLS})
    if(EXISTS "${_dll}")
      add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_dll}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMENT "Copying extra DLL: ${_dll}")
    endif()
  endforeach()

  # Qt platform plugin (qwindows)
  get_target_property(_qt6_qmake Qt6::qmake IMPORTED_LOCATION)
  get_filename_component(_qt6_bin_dir "${_qt6_qmake}" DIRECTORY)
  get_filename_component(_qt6_prefix "${_qt6_bin_dir}" DIRECTORY)
  if(EXISTS "${_qt6_prefix}/plugins/platforms/qwindows.dll")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/platforms"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_qt6_prefix}/plugins/platforms/qwindows.dll"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/platforms/qwindows.dll"
      COMMENT "Copying Qt platform plugin")
  endif()
endif()

