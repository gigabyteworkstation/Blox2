target("GfxCore")
    set_kind("static")
    set_languages("cxx14", "c99")

    local use_gl = true
    local use_d3d9 = false 
    local use_d3d11 = false

    local use_glbinding = true

    if is_plat("windows") then
        add_cxxflags("/wd4996", "/wd4244", "/wd4267", "/wd4477", {force = true})
        add_cxxflags("-Wno-attributes", "-Wno-write-strings", "-Wno-deprecated-declarations", {tools = {"clang", "gcc"}})

        add_sysincludedirs(
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/um",
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/shared"
        )

        add_defines("BOOST_ALLOW_DEPRECATED_HEADERS")
        add_defines("BOOST_BIND_GLOBAL_PLACEHOLDERS")
        add_defines("_CRT_SECURE_NO_WARNINGS")
        add_defines("BOOST_USE_WINDOWS_H")
    else
        add_cxxflags(
            "-Wno-attributes",
            "-Wno-deprecated-declarations",
            "-Wno-conversion-null",
            "-Wno-write-strings",
            {force = true}
        )
    end

    add_includedirs("include", {public = true})

    local packages = {"vcpkg::sdl3"}

    if use_gl and use_glbinding then
        table.insert(packages, "vcpkg::glbinding")
    end    

    add_packages(
        packages,
        {private = true}
    )

    add_files(
        "src/Device.cpp",
        "src/DeviceCreate.cpp",
        "src/Framebuffer.cpp",
        "src/Geometry.cpp",
        "src/Resource.cpp",
        "src/Shader.cpp",
        "src/States.cpp",
        "src/Texture.cpp",
        "src/pix.cpp"
    )

    if use_gl then 
        if is_plat("android") then
            add_files(
                "src/GL/ContextGLAndroid.mm"
            )
        elseif is_plat("macosx") then
            add_files(
                "src/GL/ContextGLMac.mm"
            )
        elseif is_plat("iphoneos") then
            add_files(
                "src/GL/ContextGLiOS.mm"
            )
        elseif is_plat("mingw", "windows", "wasm", "linux") then
            add_files(
                "src/GL/ContextGLSDL.cpp"
            )
        end

        add_files(
            "src/GL/CardboardVRGL.cpp",
            "src/GL/DeviceContextGL.cpp",
            "src/GL/DeviceGL.cpp",
            "src/GL/FramebufferGL.cpp",
            "src/GL/GeometryGL.cpp",
            "src/GL/ShaderGL.cpp",
            "src/GL/TextureGL.cpp"
        )        
    end

    if is_plat("mingw", "windows") then
        if use_d3d9 then
            add_files(
                "src/D3D9/DeviceD3D9.cpp",
                "src/D3D9/DeviceContextD3D9.cpp",
                "src/D3D9/FramebufferD3D9.cpp",
                "src/D3D9/GeometryD3D9.cpp",
                "src/D3D9/ShaderD3D9.cpp",
                "src/D3D9/TextureD3D9.cpp"
            )
           add_includedirs("include/D3D9", {public = true})
        end
        if use_d3d11 then
            add_files(
                "src/D3D11/DeviceD3D11.cpp",
                "src/D3D11/DeviceContextD3D11.cpp",
                "src/D3D11/DeviceD3D11Win32.cpp",
                "src/D3D11/FramebufferD3D11.cpp",
                "src/D3D11/GeometryD3D11.cpp",
                "src/D3D11/ShaderD3D11.cpp",
                "src/D3D11/TextureD3D11.cpp"
            )
            add_includedirs("include/D3D11", {public = true})
        end
    end

    if use_gl then 
        if use_glbinding then 
            add_defines("GFX_GLBINDING", {private = true})
        end
        add_defines("GFX_BACKEND_GL", {private = true})
    end


    if is_plat("mingw", "windows") then 
        if use_d3d9 then
            add_defines("DGFX_BACKEND_D3D9", {private = true})
        end
        if use_d3d11 then
            add_defines("DGFX_BACKEND_D3D11", {private = true})
        end
    end

    add_deps("Bullet", "G3D", "Base", "Log", "GfxBase")
target_end()