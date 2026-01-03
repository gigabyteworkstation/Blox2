#
# Copyright 2025 The Blox Source Initiative Authors.
#

include(CXXBase)

project(RbxG3D LANGUAGES CXX)

add_library(RbxG3D STATIC "")

block()
    target_include_directories(RbxG3D
            PRIVATE
                ${CMAKE_SOURCE_DIR}/External/G3D/include
                ${CMAKE_SOURCE_DIR}/Contribs/boost_1_56_0
            PUBLIC
                $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    )
    list(APPEND SOURCES
            RbxCamera.cpp
            Frustum.cpp
            RbxRay.cpp
    )
    target_sources(RbxG3D PRIVATE ${SOURCES})
endblock()

target_link_libraries(RbxG3D PRIVATE App Base Log Bullet)

blox_register_target(RbxG3D)