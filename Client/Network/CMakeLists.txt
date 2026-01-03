#
# Copyright 2025 The Blox Source Initiative Authors.
#

include(CXXBase)

project(Network LANGUAGES CXX C)

add_library(Network STATIC "")

block()
  target_include_directories(Network
          PRIVATE
            ${CMAKE_SOURCE_DIR}/Contribs/boost_1_56_0
            ${SDL_INCLUDE_DIRS}
            ${OPENAL_INCLUDE_DIRS}
            ${CMAKE_SOURCE_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/../ClientShared
          PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include/network>
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/raknet/Source>
  )
  target_compile_options(Network PRIVATE
          -Wno-write-strings
          -Wno-literal-suffix
          -Wno-overflow
          -Wno-attributes
          -Wno-deprecated-declarations
  )
  file(GLOB RAKNET_SOURCES raknet/Source/*.cpp)
  set(SOURCES ${RAKNET_SOURCES})

  if (WIN32)
  #  list(APPEND SOURCES CrashReporter.cpp)
  endif()

  list(APPEND SOURCES
    API.cpp
    BoostAppend.cpp
    ChatFilter.cpp
    Client.cpp
    ClientReplicator.cpp
    ClusterUpdateBuffer.cpp
    Compressor.cpp
    ConcurrentRakPeer.cpp
    DataBlockEncryptor.cpp
    Dictionary.cpp
    DirectPhysicsReceiver.cpp
    ErrorCompPhysicsSender2.cpp
    ErrorCompPhysicsSender.cpp
    GameConfigurer.cpp
    GamePerfMonitor.cpp
    GuidRegistryService.cpp
    InterpolatingPhysicsReceiver.cpp
    Item.cpp
    Marker.cpp
    MechanismItem.cpp
    MovementHistoryJob.cpp
    NetworkClusterPacketCache.cpp
    NetworkFilter.cpp
    NetworkOwnerJob.cpp
    NetworkPacketCache.cpp
    NetworkProfiler.cpp
    NetworkSettings.cpp
    Peer.cpp
    PersistentDataStore.cpp
    PhysicsReceiver.cpp
    PhysicsSender.cpp
    Player.cpp
    Players.cpp
    Replicator.ChangePropertyItem.cpp
    Replicator.cpp
    Replicator.DeleteInstanceItem.cpp
    Replicator.EventInvocationItem.cpp
    ReplicatorStats.cpp
    Replicator.GCJob.cpp
    Replicator.HashItem.cpp
    Replicator.ItemSender.cpp
    Replicator.MarkerItem.cpp
    Replicator.PingBackItem.cpp
    Replicator.PingItem.cpp
    Replicator.ReferencePropertyChangedItem.cpp
    Replicator.RockyItem.cpp
    Replicator.TagItem.cpp
    Replicator.JoinDataItem.cpp
    Replicator.NewInstanceItem.cpp
    Replicator.StatsItem.cpp
    Replicator.StreamJob.cpp
    rijndael.cpp
    RoundRobinPhysicsSender.cpp
    Server.cpp
    ServerReplicator.cpp
    Streaming.cpp
    TopNErrorsPhysicsSender.cpp
    Util.cpp
    WebChatFilter.cpp
  )

  target_sources(Network PRIVATE ${SOURCES})
endblock()

target_link_libraries(Network PRIVATE
        Bullet
        G3D

        RbxG3D
        AppDraw
        GfxBase
        GfxCore
        GfxRender

        Base
        Log
        App
)

blox_register_target(Network)