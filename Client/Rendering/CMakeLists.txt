blox_add_subdirectory(AppDraw)
blox_add_subdirectory(RbxG3D)
blox_add_subdirectory(GfxBase)
blox_add_subdirectory(GfxCore)
blox_add_subdirectory(GfxRender)

add_library(Rendering STATIC
        $<TARGET_OBJECTS:GfxBase>
        $<TARGET_OBJECTS:GfxCore>
        $<TARGET_OBJECTS:GfxRender>
        $<TARGET_OBJECTS:AppDraw>
        $<TARGET_OBJECTS:RbxG3D>
)


blox_register_target(Rendering)