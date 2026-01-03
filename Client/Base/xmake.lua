target("Base")
    set_kind("static")

    if is_plat("windows") then
        add_cxxflags("/wd4996", "/wd4244", "/wd4267", "/wd4477", {force = true})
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
    add_includedirs("$(projectdir)/Client/Log/include")

    add_packages("vcpkg::boost-thread", 
                 "vcpkg::boost-chrono",
                 "vcpkg::boost-filesystem",
                 "vcpkg::boost-iostreams",
                 "vcpkg::boost-system",
                 "vcpkg::boost-program-options",
                 "vcpkg::boost-date-time",
                 {public = true})

    add_files(
        "src/cpucount.cpp",
        "src/RbxAssert.cpp",
        "src/RbxFormat.cpp",
        
        "src/rbx/MathUtil.cpp",
        "src/rbx/boost.cpp",
        "src/rbx/CEvent.cpp",
        "src/rbx/Memory.cpp",
        "src/rbx/ProcessPerfCounter.cpp",
        "src/rbx/Profiler.cpp",
        "src/rbx/Signal.cpp",
        "src/rbx/TaskScheduler.cpp",
        "src/rbx/TaskScheduler.Job.cpp",
        "src/rbx/TaskScheduler.Thread.cpp",
        "src/rbx/ThreadSafe.cpp",
        "src/rbx/Time.cpp",
        "include/rbx/RbxDbgInfo.cpp",
        "src/rbx/Tasks/Coordinator.cpp",
        
        "src/util/Debug.cpp",
        "src/util/Log.cpp",
        "src/util/RbxCrash.cpp",
        "src/util/StreamHelpers.cpp"
    )

    if is_plat("windows") then 
        add_files(
            "src/rbx/Crypt.cpp",
            "src/rbx/Win/SystemUtil.cpp",
            "src/util/RegistryUtil.cpp"
        )
        
        -- Add PDH library for ProcessPerfCounter
        add_syslinks("pdh")
    end 
target_end()