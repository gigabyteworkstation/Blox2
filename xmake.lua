set_project("Blox")
set_version("1.0.0")
set_languages("cxx14")

-- Remove this line:
-- set_toolchains("clang-cl")

add_rules("mode.debug", "mode.release")

add_requires("vcpkg::boost-thread", 
             "vcpkg::boost-chrono",
             "vcpkg::boost-iostreams",
             "vcpkg::boost-filesystem",
             "vcpkg::boost-system",
             "vcpkg::boost-program-options",
             "vcpkg::boost-date-time", 
             "vcpkg::sdl3",
             "vcpkg::openal-soft", 
             "vcpkg::glad",        
             "vcpkg::curl",
             {configs = {
                 vcpkg_triplet = is_plat("windows") and "x64-windows" or nil
             }})

if is_plat("windows") then
    add_defines("_CRT_SECURE_NO_WARNINGS", "WIN32_LEAN_AND_MEAN")
    add_syslinks("user32", "ws2_32", "wldap32", "crypt32", "normaliz", "advapi32")
end

includes("External/Bullet")
includes("Client/Base")
includes("Client/Log")
includes("Client/App")

includes("External/G3D")