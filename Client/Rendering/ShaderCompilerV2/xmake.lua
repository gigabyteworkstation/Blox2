target("ShaderCompilerV2")
    set_kind("binary")

    if is_plat("windows") then
        add_sysincludedirs(
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/um",
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/shared"
        )
        add_syslinks("user32", "ws2_32", "wldap32", "crypt32", "normaliz", 
                    "advapi32", "avrt", "secur32", "onecore", "ole32",
                    "imm32",   
                    "gdi32",    
                    "opengl32",
                    "version"
        ) 

        add_defines("BOOST_ALLOW_DEPRECATED_HEADERS")
        add_defines("BOOST_BIND_GLOBAL_PLACEHOLDERS")
        add_defines("_CRT_SECURE_NO_WARNINGS")
        add_defines("BOOST_USE_WINDOWS_H")
    end 

    set_optimize("aggressive")

    add_packages(
        "vcpkg::boost-json",
        "vcpkg::boost-filesystem", 
        "vcpkg::xxhash",
    {private = true})

    add_includedirs("include", {public = true})

    add_files(
        "src/ShaderCompiler.cpp"
    )

    add_deps("SDL_shadercross", "mojoshader", "Base", "Log")
target_end()