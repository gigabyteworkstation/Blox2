#
# Copyright 2025 The Blox Source Initiative Authors.
#

include(CXXBase)

project(GfxRender LANGUAGES CXX C)

add_library(GfxRender STATIC "")
#add_subdirectory(freetype)

add_definitions(-DFT2_BUILD_LIBRARY)


block()
    target_include_directories(GfxRender
            PRIVATE
                ${CMAKE_SOURCE_DIR}/Contribs/boost_1_56_0
                ${CMAKE_CURRENT_SOURCE_DIR}/../../ClientShared
                ${CMAKE_CURRENT_SOURCE_DIR}/freetype/include
                ${CMAKE_CURRENT_SOURCE_DIR}/freetype/src
                ${SDL_INCLUDE_DIRS}
            PUBLIC
                $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    )
    target_compile_options(GfxRender PRIVATE
            -Wno-attributes
            -Wno-deprecated-declarations
            -Wno-write-string
    )
    set(BASE_SRCS
            freetype/src/autofit/autofit.c
            freetype/src/base/ftbase.c
            freetype/src/base/ftbbox.c
            freetype/src/base/ftbdf.c
            freetype/src/base/ftbitmap.c
            freetype/src/base/ftcid.c
            freetype/src/base/ftfntfmt.c
            freetype/src/base/ftfstype.c
            freetype/src/base/ftgasp.c
            freetype/src/base/ftglyph.c
            freetype/src/base/ftgxval.c
            freetype/src/base/ftinit.c
            freetype/src/base/ftlcdfil.c
            freetype/src/base/ftmm.c
            freetype/src/base/ftotval.c
            freetype/src/base/ftpatent.c
            freetype/src/base/ftpfr.c
            freetype/src/base/ftstroke.c
            freetype/src/base/ftsynth.c
            freetype/src/base/ftsystem.c
            freetype/src/base/fttype1.c
            freetype/src/base/ftwinfnt.c
            freetype/src/bdf/bdf.c
            freetype/src/bzip2/ftbzip2.c
            freetype/src/cache/ftcache.c
            freetype/src/cff/cff.c
            freetype/src/cid/type1cid.c
            freetype/src/gzip/ftgzip.c
            freetype/src/lzw/ftlzw.c
            freetype/src/pcf/pcf.c
            freetype/src/pfr/pfr.c
            freetype/src/psaux/psaux.c
            freetype/src/pshinter/pshinter.c
            freetype/src/psnames/psnames.c
            freetype/src/raster/raster.c
            freetype/src/sfnt/sfnt.c
            freetype/src/smooth/smooth.c
            freetype/src/truetype/truetype.c
            freetype/src/type1/type1.c
            freetype/src/type42/type42.c
            freetype/src/winfonts/winfnt.c
    )
    list(APPEND SOURCES
            RenderQueue.cpp
            RenderView.cpp
            SpatialHashedScene.cpp
            ParticleEmitter.cpp
            TextureRef.cpp
            GlobalShaderData.cpp
            SSAO.cpp
            RenderNode.cpp
            Material.cpp
            Image.cpp
            CullableSceneNode.cpp
            FastCluster.cpp
            RenderCamera.cpp
            TextureManager.cpp
            LightGrid.cpp
            MaterialGenerator.cpp
            MegaCluster.cpp
            TextureCompositor.cpp
            GeometryGenerator.cpp
            Sky.cpp
            VertexStreamer.cpp
            AdornRender.cpp
            Water.cpp
            Emitter.cpp
            stdafx.cpp
            LightObject.cpp
            TypesetterBitmap.cpp
            SceneManager.cpp
            ScreenSpaceEffect.cpp
            VisualEngine.cpp
            ShaderManager.cpp
            SceneUpdater.cpp
            SuperCluster.cpp
            ObjectExporter.cpp
            EnvMap.cpp
            ExplosionEmitter.cpp
            CustomEmitter.cpp
            SmoothCluster.cpp
            TextureAtlas.cpp
            TypesetterDynamic.cpp
    )
    target_sources(GfxRender PRIVATE
            ${BASE_SRCS}
            ${SOURCES}
    )
endblock()

target_link_libraries(GfxRender PRIVATE
        Bullet
        G3D
        App
        Base
        Log
        RbxG3D
        GfxCore
        GfxBase
        AppDraw
)

blox_register_target(GfxRender)