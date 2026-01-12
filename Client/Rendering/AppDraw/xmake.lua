target("AppDraw")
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

    add_includedirs("$(projectdir)/Client/Rendering/GfxBase/include", {public = false})

    add_files(
        "src/Draw.cpp",
        "src/DrawAdorn.cpp",
        "src/HitTest.cpp"
    )
    
    add_deps("Bullet", "G3D", "RbxG3D", "Base", "Log", "App")
target_end()