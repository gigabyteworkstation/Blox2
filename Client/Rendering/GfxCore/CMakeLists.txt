#
# Copyright 2025 The Blox Source Initiative Authors.
#

include(CXXBase)

project(GfxCore LANGUAGES CXX)

add_library(GfxCore STATIC "")

block()
    set(GFX_SOURCES
            Device.cpp
            DeviceCreate.cpp
            Framebuffer.cpp
            Geometry.cpp
            Resource.cpp
            Shader.cpp
            States.cpp
            Texture.cpp
            pix.cpp
    )

    if(GFX_USE_GL)
        if(ANDROID)
            list(APPEND GFX_SOURCES GL/ContextGLAndroid.cpp)
        elseif(APPLE)
            list(APPEND GFX_SOURCES GL/ContextGLEAGL.mm GL/ContextGLNSGL.mm)
        elseif(UNIX OR EMSCRIPTEN OR WIN32)
            list(APPEND GFX_SOURCES GL/ContextGLSDL.cpp)
        endif()

        list(APPEND GFX_SOURCES
                GL/CardboardVRGL.cpp
                GL/DeviceContextGL.cpp
                GL/DeviceGL.cpp
                GL/FramebufferGL.cpp
                GL/GeometryGL.cpp
                GL/ShaderGL.cpp
                GL/TextureGL.cpp
        )
    endif()

    if(WIN32)
        if(GFX_USE_D3D9)
            list(APPEND GFX_SOURCES
                    D3D9/DeviceD3D9.cpp
                    D3D9/DeviceContextD3D9.cpp
                    D3D9/FramebufferD3D9.cpp
                    D3D9/GeometryD3D9.cpp
                    D3D9/ShaderD3D9.cpp
                    D3D9/TextureD3D9.cpp
            )
        endif()
        if(GFX_USE_D3D11)
            list(APPEND GFX_SOURCES
                    D3D11/DeviceD3D11.cpp
                    D3D11/DeviceContextD3D11.cpp
                    D3D11/DeviceD3D11Win32.cpp
                    D3D11/FramebufferD3D11.cpp
                    D3D11/GeometryD3D11.cpp
                    D3D11/ShaderD3D11.cpp
                    D3D11/TextureD3D11.cpp
            )
        endif()
    endif()

    target_include_directories(GfxCore
            PRIVATE
                ${CMAKE_SOURCE_DIR}/Contribs/boost_1_56_0
                ${CMAKE_SOURCE_DIR}/Client/ClientShared
                ${CMAKE_SOURCE_DIR}/Client/App/include
                ${SDL_INCLUDE_DIRS}
            PUBLIC
                $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    )

    if(GFX_USE_GL)
        set(GL_INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/GL)
        if (GFX_USE_GLAD)
            list(APPEND GL_INCLUDES ${GLAD_INCLUDE_DIRS})
        endif()
        target_include_directories(GfxCore PRIVATE ${GL_INCLUDES})
    endif()

    if (GFX_USE_GL AND GFX_USE_GLAD)
    add_dependencies(GfxCore glad)
    target_link_libraries(GfxCore PRIVATE GLAD::GLAD)
endif()

    if(WIN32 AND GFX_USE_D3D9)
        target_include_directories(GfxCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/D3D9)
    endif()

    if(WIN32 AND GFX_USE_D3D11)
        target_include_directories(GfxCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/D3D11)
    endif()

    if(GFX_USE_GL)
        if (GFX_USE_GLAD)
            target_compile_definitions(GfxCore PRIVATE -DGFX_GLAD)
        endif()
        target_compile_definitions(GfxCore PRIVATE -DGFX_BACKEND_GL)
    endif()
    if(WIN32 AND GFX_USE_D3D9)
        target_compile_definitions(GfxCore PRIVATE -DGFX_BACKEND_D3D9)
    endif()
    if(WIN32 AND GFX_USE_D3D11)
        target_compile_definitions(GfxCore PRIVATE -DGFX_BACKEND_D3D11)
    endif()
    target_sources(GfxCore PRIVATE
            ${GFX_SOURCES}
    )
endblock()

target_link_libraries(GfxCore PRIVATE
        Bullet
        G3D
        Base
        Log
        GfxBase
)

blox_register_target(GfxCore)