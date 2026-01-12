target("Network")
    set_kind("static")
    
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
            "/wd4312",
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
    add_includedirs("include/network", {public = true})

    add_includedirs("$(projectdir)/Client/App/include", {public = false})
    add_includedirs("$(projectdir)/Client/ClientShared/include", {public = false})
    add_includedirs("$(projectdir)/Client/Rendering/RbxG3D/include", {public = false})
    add_includedirs("$(projectdir)/Client/Rendering/AppDraw/include", {public = false})
    add_includedirs("$(projectdir)/Client/Rendering/GfxBase/include", {public = false})
    add_includedirs("$(projectdir)/Client/Rendering/GfxCore/include", {public = false})
    add_includedirs("$(projectdir)/Client/Rendering/GfxRender", {public = false})

    add_files(
        "src/API.cpp",
        "src/BoostAppend.cpp",
        "src/ChatFilter.cpp",
        "src/Client.cpp",
        "src/ClientReplicator.cpp",
        "src/ClusterUpdateBuffer.cpp",
        "src/Compressor.cpp",
        "src/ConcurrentRakPeer.cpp",
        "src/DataBlockEncryptor.cpp",
        "src/Dictionary.cpp",
        "src/DirectPhysicsReceiver.cpp",
        "src/ErrorCompPhysicsSender2.cpp",
        "src/ErrorCompPhysicsSender.cpp",
        "src/GameConfigurer.cpp",
        "src/GamePerfMonitor.cpp",
        "src/GuidRegistryService.cpp",
        "src/InterpolatingPhysicsReceiver.cpp",
        "src/Item.cpp",
        "src/Marker.cpp",
        "src/MechanismItem.cpp",
        "src/MovementHistoryJob.cpp",
        "src/NetworkClusterPacketCache.cpp",
        "src/NetworkFilter.cpp",
        "src/NetworkOwnerJob.cpp",
        "src/NetworkPacketCache.cpp",
        "src/NetworkProfiler.cpp",
        "src/NetworkSettings.cpp",
        "src/Peer.cpp",
        "src/PersistentDataStore.cpp",
        "src/PhysicsReceiver.cpp",
        "src/PhysicsSender.cpp",
        "src/Player.cpp",
        "src/Players.cpp",
        "src/Replicator.ChangePropertyItem.cpp",
        "src/Replicator.cpp",
        "src/Replicator.DeleteInstanceItem.cpp",
        "src/Replicator.EventInvocationItem.cpp",
        "src/ReplicatorStats.cpp",
        "src/Replicator.GCJob.cpp",
        "src/Replicator.HashItem.cpp",
        "src/Replicator.ItemSender.cpp",
        "src/Replicator.MarkerItem.cpp",
        "src/Replicator.PingBackItem.cpp",
        "src/Replicator.PingItem.cpp",
        "src/Replicator.ReferencePropertyChangedItem.cpp",
        "src/Replicator.RockyItem.cpp",
        "src/Replicator.TagItem.cpp",
        "src/Replicator.JoinDataItem.cpp",
        "src/Replicator.NewInstanceItem.cpp",
        "src/Replicator.StatsItem.cpp",
        "src/Replicator.StreamJob.cpp",
        "src/rijndael.cpp",
        "src/RoundRobinPhysicsSender.cpp",
        "src/Server.cpp",
        "src/ServerReplicator.cpp",
        "src/Streaming.cpp",
        "src/TopNErrorsPhysicsSender.cpp",
        "src/Util.cpp",
        "src/WebChatFilter.cpp"
    )
    
    add_deps("Raknet", "Bullet", "G3D", "Base", "Log")
target_end()