set_project("Blox")
set_version("1.0.0")
set_languages("cxx14")

add_rules("mode.debug", "mode.release")

add_requires("vcpkg::boost-thread", 
             "vcpkg::boost-chrono",
             "vcpkg::boost-iostreams",
             "vcpkg::boost-filesystem",
             "vcpkg::boost-system",
             "vcpkg::boost-program-options",
             "vcpkg::boost-date-time", 
             "vcpkg::boost-functional",
             "vcpkg::boost-lockfree",
             "vcpkg::boost-json",
             "vcpkg::sdl3",
             "vcpkg::openal-soft", 
             "vcpkg::curl",
             "vcpkg::zlib",
             "vcpkg::glbinding",
             "vcpkg::fmt",
             "vcpkg::xxhash",
             {configs = {
                 vcpkg_triplet = is_mode("debug") and "x64-windows" or nil,
                 debug = is_mode("debug")  
             }})

if is_plat("windows") then
    add_defines("_CRT_SECURE_NO_WARNINGS", "WIN32_LEAN_AND_MEAN")
end


includes("External/G3D")
includes("External/Raknet")
includes("External/Bullet")
includes("External/Freetype")
includes("External/SDL_shadercross")
includes("External/mojoshader")

includes("Client/Base")
includes("Client/Log")
includes("Client/App")
includes("Client/Network")

includes("Client/Rendering/AppDraw")
includes("Client/Rendering/RbxG3D")
includes("Client/Rendering/GfxBase")
includes("Client/Rendering/GfxCore")
includes("Client/Rendering/GfxRender")
includes("Client/Rendering/ShaderCompilerV2")

target("blox")
    set_kind("binary")

    add_packages("vcpkg::boost-thread", 
                 "vcpkg::boost-chrono",
                 "vcpkg::boost-iostreams",
                 "vcpkg::boost-filesystem",
                 "vcpkg::boost-system",
                 "vcpkg::boost-date-time",
                 "vcpkg::sdl3",
                 "vcpkg::openal-soft",
                 "vcpkg::curl",
                 "vcpkg::zlib",
                 "vcpkg::fmt"
    )

    if is_plat("windows") then
        add_cxxflags("/wd4996", "/wd4244", "/wd4267", "/wd4477", {force = true})
        add_sysincludedirs(
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/um",
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/shared"
        )
        add_linkdirs(
            "C:/Program Files (x86)/Windows Kits/10/Lib/10.0.22621.0/um/x64"
        )
        add_defines("BOOST_ALLOW_DEPRECATED_HEADERS")
        add_defines("BOOST_BIND_GLOBAL_PLACEHOLDERS") 
        add_defines("_CRT_SECURE_NO_WARNINGS")
        
        add_defines("BOOST_USE_WINDOWS_H")
           
        add_syslinks("user32", "ws2_32", "wldap32", "crypt32", "normaliz", 
                     "advapi32", "avrt", "secur32", "onecore", "ole32",
                     "imm32",   
                     "gdi32",    
                     "opengl32",
                     "version"
        ) 
    else 
        add_cxxflags(
            "-Wno-attributes",
            "-Wno-deprecated-declarations",
            "-Wno-conversion-null",
            "-Wno-write-strings",
            {force = true}
        )
    end

    if is_mode("release") and is_plat("windows") then
        --add_ldflags("/LTCG", {force = true})
        add_cxxflags("/GL", {force = true})
        set_optimize("fastest")
    end

    add_includedirs(
        "Client/ClientBase/include",
        "Client/ClientShared/include",
        {private = true}
    )

    local cxx_files = { 
        "Client/App/src/script/LuaVMDummy.cpp",

        "Client/ClientShared/src/StringConv.cpp",
        "Client/ClientShared/src/SimpleJSON.cpp",
        "Client/ClientShared/src/format_string.cpp",
        "Client/ClientShared/src/Mobile/CookiesEngine.cpp",

        "Client/ClientBase/src/RenderSettingsItem.cpp",

        "Client/FunctionMarshaller.cpp",
        "Client/View.cpp",
        "Client/RenderJob.cpp",
        "Client/UserInput.cpp",
        "Client/main.cxx"
    }
    add_files(cxx_files)

    add_deps("Network", "App", "Base", "Log", "G3D", "GfxCore", "GfxBase", "GfxRender", "RbxG3D", "AppDraw", "Bullet")
target_end()