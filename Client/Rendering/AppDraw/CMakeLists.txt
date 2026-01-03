#
# Copyright 2025 The Blox Source Initiative Authors.
#

include(CXXBase)

project(AppDraw LANGUAGES CXX)

add_library(AppDraw STATIC "")

block()
    target_include_directories(AppDraw
            PRIVATE
                ${CMAKE_SOURCE_DIR}/Contribs/boost_1_56_0
            PUBLIC
                $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    )
    list(APPEND SOURCES
            Draw.cpp
            DrawAdorn.cpp
            HitTest.cpp
    )
    target_sources(AppDraw PRIVATE ${SOURCES})
endblock()

target_link_libraries(AppDraw PRIVATE
        Bullet
        G3D
        RbxG3D
        GfxBase
        Base
        Log
        App
)

blox_register_target(AppDraw)