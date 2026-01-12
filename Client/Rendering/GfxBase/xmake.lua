target("GfxBase")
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

    add_includedirs("include", {public = true})

    add_files(
        "src/IAdornableCollector.cpp",
        "src/RenderSettings.cpp",
        "src/Adorn.cpp",
        "src/RenderCaps.cpp",
        "src/GfxPart.cpp",
        "src/RenderStats.cpp",
        "src/FileMeshData.cpp",
        "src/PartIdentifier.cpp",
        "src/AdornSurface.cpp",
        "src/FrameRateManager.cpp",
        "src/ViewBase.cpp",
        "src/AdornBillboarder.cpp",
        "src/AdornBillboarder2D.cpp",
        "src/ViewportBillboarder.cpp"
    )
    
    add_deps("Bullet", "G3D", "RbxG3D", "AppDraw", "Base", "Log", "App")
target_end()