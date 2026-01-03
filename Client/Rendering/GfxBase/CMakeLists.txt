#
# Copyright 2025 The Blox Source Initiative Authors.
#

include(CXXBase)

project(GfxBase LANGUAGES CXX)

add_library(GfxBase STATIC "")

block()
    target_include_directories(GfxBase
            PRIVATE
                ${CMAKE_SOURCE_DIR}/Contribs/boost_1_56_0
                ${CMAKE_SOURCE_DIR}/Client/App/include
                ${SDL_INCLUDE_DIRS}
            PUBLIC
                $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    )
    list(APPEND SOURCES
            IAdornableCollector.cpp
            RenderSettings.cpp
            Adorn.cpp
            RenderCaps.cpp
            GfxPart.cpp
            RenderStats.cpp
            FileMeshData.cpp
            PartIdentifier.cpp
            AdornSurface.cpp
            FrameRateManager.cpp
            ViewBase.cpp
            AdornBillboarder.cpp
            AdornBillboarder2D.cpp
            ViewportBillboarder.cpp
    )
    target_sources(GfxBase PRIVATE ${SOURCES} ${HEADERS})
endblock()

target_link_libraries(GfxBase PRIVATE
        Bullet
        G3D
        RbxG3D
        AppDraw
        Base
        Log
        App
)

blox_register_target(GfxBase)