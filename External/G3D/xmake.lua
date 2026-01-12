target("G3D")
    set_kind("static")
    set_languages("cxx14", "c99")

    if is_plat("windows") then
        add_cxxflags("/wd4996", "/wd4244", "/wd4267", "/wd4477", {force = true})
        add_sysincludedirs(
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/um",
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/shared"
        )
        add_defines("_CRT_SECURE_NO_WARNINGS")
    else
        add_cxxflags(
            "-Wno-attributes",
            "-Wno-deprecated-declarations",
            "-Wno-conversion-null",
            "-Wno-write-strings",
            {force = true}
        )
    end

    add_includedirs("include/png", "ijg")
    
    add_includedirs("include", {public = true})
    add_includedirs("$(projectdir)/Client/Rendering/RbxG3D/include", {public = true})

    add_headerfiles(
        "ijg/*.h",
        "include/png/*.h",
        "include/G3D/*.h"
    )

    add_files("ijg/*.c", "png/*.c", "ijg/jaricom.c")
    
    remove_files(
        "ijg/jidctred.c",
        "ijg/jdphuff.c",
        "ijg/jmemansi.c",
        "ijg/jcphuff.c"
    )

    add_files("g3dcpp/*.cpp")

    add_deps("Bullet", "Log")
target_end()