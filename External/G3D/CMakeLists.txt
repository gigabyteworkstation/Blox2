#
# Copyright 2025 The Blox Source Initiative Authors.
#

include(CXXBase)
include(Functions)

project(G3D LANGUAGES C CXX)

add_library(G3D STATIC "")

block()
  target_include_directories(G3D
          PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include/gl
            ${CMAKE_CURRENT_SOURCE_DIR}/include/png
            ${CMAKE_CURRENT_SOURCE_DIR}/include/zip
            ${CMAKE_CURRENT_SOURCE_DIR}/ijg
          PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/Client/Rendering/RbxG3D/include>
  )
  auto_sources(G3D_HEADERS "*.h"
          "ijg;include/png;include/gl;include/zip;include/g3d"
  )
  auto_sources(THIRD_PARTY_SOURCES "*.c" "ijg;png;zip")
  list(REMOVE_ITEM THIRD_PARTY_SOURCES
          ${CMAKE_CURRENT_SOURCE_DIR}/ijg/jidctred.c
          ${CMAKE_CURRENT_SOURCE_DIR}/ijg/jdphuff.c
          ${CMAKE_CURRENT_SOURCE_DIR}/ijg/jmemansi.c
          ${CMAKE_CURRENT_SOURCE_DIR}/ijg/jcphuff.c
  )
  auto_sources(G3D_CPP_SOURCES "*.cpp" "g3dcpp")
  target_sources(G3D PRIVATE
          ${G3D_HEADERS}
          ${THIRD_PARTY_SOURCES}
          ${G3D_CPP_SOURCES}
  )
endblock()

target_link_libraries(G3D PRIVATE
        Bullet
        Log
)

blox_register_target(G3D)