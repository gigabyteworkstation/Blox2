target("mojoshader")
    set_kind("static")

    if is_plat("windows") then
        add_sysincludedirs(
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/um",
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/shared"
        )
        add_linkdirs(
            "C:/Program Files (x86)/Windows Kits/10/Lib/10.0.22621.0/um/x64"
        )
    end

    add_defines("MOJOSHADER_NO_VERSION_INCLUDE", {public = true})

    add_includedirs("include", {public = true})

    add_files(
        "src/mojoshader.c",
        "src/mojoshader_common.c",
        "src/mojoshader_lexer.c",
        "src/mojoshader_preprocessor.c"
    )
target_end()