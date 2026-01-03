target("Log")
    set_kind("static")

    if is_plat("windows") then
        add_sysincludedirs(
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/um",
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/shared"
        )
        add_syslinks("ws2_32")
    end

    add_includedirs("include", {public = true})
    add_includedirs("$(projectdir)/Client/Base/include", {public = false})
    
    add_packages("vcpkg::boost-thread", 
                 "vcpkg::boost-chrono", 
                 {public = true})
   

    add_files(
        "src/FastLog.cpp",
        "src/FastLogStream.cpp"
    )

target_end()