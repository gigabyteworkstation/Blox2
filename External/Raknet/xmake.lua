target("Raknet")
    set_kind("object")

     if is_plat("windows") then
        add_cxxflags(  
            "/wd4996", 
            "/wd4244", 
            "/wd4267", 
            "/wd4477",    
            "/wd4267",  
            "/wd4244",  
            "/wd4996", 
            "/wd4018", 
            {force = true}
        )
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
            "-Wno-write-strings",
            "-Wno-deprecated-declarations",
            "-Wno-sign-compare",
            "-Wno-unused-variable",
            "-Wno-unused-parameter",
            {force = true}
        )
    end

    add_includedirs("include", {public = true})

    add_files("src/*.cpp")
    add_files("src/SQLite3Plugin/*.cpp")

    if is_plat("windows") then
        add_defines("_CRT_SECURE_NO_WARNINGS")
        add_syslinks("ws2_32")
    elseif is_plat("linux") then
        add_syslinks("pthread")
    end
    add_deps("Base", "Log")
target_end()