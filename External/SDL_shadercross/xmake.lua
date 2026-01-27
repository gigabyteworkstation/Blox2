add_requires(
    "vcpkg::spirv-cross",
    "vcpkg::spirv-headers",
    "vcpkg::spirv-tools",
    "vcpkg::directx-dxc",
    {configs = {
        vcpkg_triplet = is_mode("debug") and "x64-windows" or nil,
        debug = is_mode("debug")  
}})

target("SDL_shadercross")
    set_kind("static")

    if is_plat("windows") then
        add_sysincludedirs(
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/um",
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/shared"
        )
        add_linkdirs(
            "C:/Program Files (x86)/Windows Kits/10/Lib/10.0.22621.0/um/x64"
        )
        add_defines("SDL_SHADERCROSS_DXC")
    end

    add_includedirs("include", {public = true})

    add_packages(
        "vcpkg::sdl3",
        "vcpkg::spirv-cross",
        "vcpkg::spirv-headers",
        "vcpkg::spirv-tools",
        "vcpkg::directx-dxc",
    {public = true})
   
    add_files(
        "src/SDL_shadercross.c"
    )
target_end()