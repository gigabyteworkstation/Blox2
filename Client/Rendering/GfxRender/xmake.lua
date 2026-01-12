target("GfxRender")
    set_kind("static")
    set_languages("cxx14", "c99")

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

    add_packages(
        "vcpkg::sdl3", 
        {public = true}
    )

    add_deps("Freetype")

    add_includedirs("include", {public = true})

    add_files(
        "src/RenderQueue.cpp",
        "src/RenderView.cpp",
        "src/SpatialHashedScene.cpp",
        "src/ParticleEmitter.cpp",
        "src/TextureRef.cpp",
        "src/GlobalShaderData.cpp",
        "src/SSAO.cpp",
        "src/RenderNode.cpp",
        "src/Material.cpp",
        "src/Image.cpp",
        "src/CullableSceneNode.cpp",
        "src/FastCluster.cpp",
        "src/RenderCamera.cpp",
        "src/TextureManager.cpp",
        "src/LightGrid.cpp",
        "src/MaterialGenerator.cpp",
        "src/MegaCluster.cpp",
        "src/TextureCompositor.cpp",
        "src/GeometryGenerator.cpp",
        "src/Sky.cpp",
        "src/VertexStreamer.cpp",
        "src/AdornRender.cpp",
        "src/Water.cpp",
        "src/Emitter.cpp",
        "src/stdafx.cpp",
        "src/LightObject.cpp",
        "src/TypesetterBitmap.cpp",
        "src/SceneManager.cpp",
        "src/ScreenSpaceEffect.cpp",
        "src/VisualEngine.cpp",
        "src/ShaderManager.cpp",
        "src/SceneUpdater.cpp",
        "src/SuperCluster.cpp",
        "src/ObjectExporter.cpp",
        "src/EnvMap.cpp",
        "src/ExplosionEmitter.cpp",
        "src/CustomEmitter.cpp",
        "src/SmoothCluster.cpp",
        "src/TextureAtlas.cpp",
        "src/TypesetterDynamic.cpp"
    )
    
    add_deps("Bullet", "G3D", "RbxG3D", "GfxCore", "GfxBase", "AppDraw", "Base", "Log", "App")
target_end()