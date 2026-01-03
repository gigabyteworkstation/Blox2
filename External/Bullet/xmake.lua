target("Bullet")
    set_kind("static")
    set_languages("cxx14")

    if is_plat("windows") then
        add_cxxflags("/wd4996", "/wd4244", "/wd4267", "/wd4477", {force = true})
        add_sysincludedirs(
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/um",
            "C:/Program Files (x86)/Windows Kits/10/Include/10.0.22621.0/shared"
        )
        add_defines("_CRT_SECURE_NO_WARNINGS")
    else
        add_cxxflags("-Wno-attributes", "-Wno-deprecated-declarations", 
                     "-Wno-conversion-null", "-Wno-write-strings", {force = true})
    end

    add_includedirs(".", {public = true})

    add_files(
        "BulletCollision/BroadphaseCollision/btAxisSweep3.cpp",
        "BulletCollision/BroadphaseCollision/btBroadphaseProxy.cpp",
        "BulletCollision/BroadphaseCollision/btCollisionAlgorithm.cpp",
        "BulletCollision/BroadphaseCollision/btDbvt.cpp",
        "BulletCollision/BroadphaseCollision/btDbvtBroadphase.cpp",
        "BulletCollision/BroadphaseCollision/btDispatcher.cpp",
        "BulletCollision/BroadphaseCollision/btMultiSapBroadphase.cpp",
        "BulletCollision/BroadphaseCollision/btOverlappingPairCache.cpp",
        "BulletCollision/BroadphaseCollision/btQuantizedBvh.cpp",
        "BulletCollision/BroadphaseCollision/btSimpleBroadphase.cpp"
    )

    add_files(
        "BulletCollision/CollisionDispatch/btActivatingCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btBox2dBox2dCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btBoxBoxCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btBoxBoxDetector.cpp",
        "BulletCollision/CollisionDispatch/btCollisionDispatcher.cpp",
        "BulletCollision/CollisionDispatch/btCollisionObject.cpp",
        "BulletCollision/CollisionDispatch/btCollisionWorld.cpp",
        "BulletCollision/CollisionDispatch/btCompoundCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btCompoundCompoundCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btConvex2dConvex2dAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btConvexConcaveCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btConvexConvexAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btConvexPlaneCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btDefaultCollisionConfiguration.cpp",
        "BulletCollision/CollisionDispatch/btEmptyCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btGhostObject.cpp",
        "BulletCollision/CollisionDispatch/btHashedSimplePairCache.cpp",
        "BulletCollision/CollisionDispatch/btInternalEdgeUtility.cpp",
        "BulletCollision/CollisionDispatch/btManifoldResult.cpp",
        "BulletCollision/CollisionDispatch/btSimulationIslandManager.cpp"
    )

    add_files(
        "BulletCollision/CollisionDispatch/btSphereBoxCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btSphereSphereCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btSphereTriangleCollisionAlgorithm.cpp",
        "BulletCollision/CollisionDispatch/btUnionFind.cpp",
        "BulletCollision/CollisionDispatch/SphereTriangleDetector.cpp"
    )

    add_files(
        "BulletCollision/CollisionShapes/btBox2dShape.cpp",
        "BulletCollision/CollisionShapes/btBoxShape.cpp",
        "BulletCollision/CollisionShapes/btBvhTriangleMeshShape.cpp",
        "BulletCollision/CollisionShapes/btCapsuleShape.cpp",
        "BulletCollision/CollisionShapes/btCollisionShape.cpp",
        "BulletCollision/CollisionShapes/btCompoundShape.cpp",
        "BulletCollision/CollisionShapes/btConcaveShape.cpp",
        "BulletCollision/CollisionShapes/btConeShape.cpp",
        "BulletCollision/CollisionShapes/btConvex2dShape.cpp",
        "BulletCollision/CollisionShapes/btConvexHullShape.cpp",
        "BulletCollision/CollisionShapes/btConvexInternalShape.cpp",
        "BulletCollision/CollisionShapes/btConvexPointCloudShape.cpp",
        "BulletCollision/CollisionShapes/btConvexPolyhedron.cpp",
        "BulletCollision/CollisionShapes/btConvexShape.cpp",
        "BulletCollision/CollisionShapes/btConvexTriangleMeshShape.cpp",
        "BulletCollision/CollisionShapes/btCylinderShape.cpp",
        "BulletCollision/CollisionShapes/btEmptyShape.cpp",
        "BulletCollision/CollisionShapes/btHeightfieldTerrainShape.cpp",
        "BulletCollision/CollisionShapes/btMinkowskiSumShape.cpp",
        "BulletCollision/CollisionShapes/btMultimaterialTriangleMeshShape.cpp"
    )

    add_files(
        "BulletCollision/CollisionShapes/btMultiSphereShape.cpp",
        "BulletCollision/CollisionShapes/btOptimizedBvh.cpp",
        "BulletCollision/CollisionShapes/btPolyhedralConvexShape.cpp",
        "BulletCollision/CollisionShapes/btScaledBvhTriangleMeshShape.cpp",
        "BulletCollision/CollisionShapes/btShapeHull.cpp",
        "BulletCollision/CollisionShapes/btSphereShape.cpp",
        "BulletCollision/CollisionShapes/btStaticPlaneShape.cpp",
        "BulletCollision/CollisionShapes/btStridingMeshInterface.cpp",
        "BulletCollision/CollisionShapes/btTetrahedronShape.cpp",
        "BulletCollision/CollisionShapes/btTriangleBuffer.cpp",
        "BulletCollision/CollisionShapes/btTriangleCallback.cpp",
        "BulletCollision/CollisionShapes/btTriangleIndexVertexArray.cpp",
        "BulletCollision/CollisionShapes/btTriangleIndexVertexMaterialArray.cpp",
        "BulletCollision/CollisionShapes/btTriangleMesh.cpp",
        "BulletCollision/CollisionShapes/btTriangleMeshShape.cpp",
        "BulletCollision/CollisionShapes/btUniformScalingShape.cpp"
    )

    add_files(
        "BulletCollision/Gimpact/btContactProcessing.cpp",
        "BulletCollision/Gimpact/btGenericPoolAllocator.cpp",
        "BulletCollision/Gimpact/btGImpactBvh.cpp",
        "BulletCollision/Gimpact/btGImpactCollisionAlgorithm.cpp",
        "BulletCollision/Gimpact/btGImpactQuantizedBvh.cpp",
        "BulletCollision/Gimpact/btGImpactShape.cpp",
        "BulletCollision/Gimpact/btTriangleShapeEx.cpp",
        "BulletCollision/Gimpact/gim_box_set.cpp",
        "BulletCollision/Gimpact/gim_contact.cpp",
        "BulletCollision/Gimpact/gim_memory.cpp",
        "BulletCollision/Gimpact/gim_tri_collision.cpp"
    )
    add_files(
        "BulletCollision/NarrowPhaseCollision/btContinuousConvexCollision.cpp",
        "BulletCollision/NarrowPhaseCollision/btConvexCast.cpp",
        "BulletCollision/NarrowPhaseCollision/btGjkConvexCast.cpp",
        "BulletCollision/NarrowPhaseCollision/btGjkEpa2.cpp",
        "BulletCollision/NarrowPhaseCollision/btGjkEpaPenetrationDepthSolver.cpp",
        "BulletCollision/NarrowPhaseCollision/btGjkPairDetector.cpp",
        "BulletCollision/NarrowPhaseCollision/btMinkowskiPenetrationDepthSolver.cpp",
        "BulletCollision/NarrowPhaseCollision/btPersistentManifold.cpp",
        "BulletCollision/NarrowPhaseCollision/btPolyhedralContactClipping.cpp",
        "BulletCollision/NarrowPhaseCollision/btRaycastCallback.cpp",
        "BulletCollision/NarrowPhaseCollision/btSubSimplexConvexCast.cpp",
        "BulletCollision/NarrowPhaseCollision/btVoronoiSimplexSolver.cpp"
    )

    add_files(
        "BulletDynamics/Character/btKinematicCharacterController.cpp",
        "BulletDynamics/ConstraintSolver/btConeTwistConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btContactConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btFixedConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btGearConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btGeneric6DofConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btGeneric6DofSpringConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btHinge2Constraint.cpp",
        "BulletDynamics/ConstraintSolver/btHingeConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btPoint2PointConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btSequentialImpulseConstraintSolver.cpp",
        "BulletDynamics/ConstraintSolver/btSliderConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btSolve2LinearConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btTypedConstraint.cpp",
        "BulletDynamics/ConstraintSolver/btUniversalConstraint.cpp",
        "BulletDynamics/Dynamics/btDiscreteDynamicsWorld.cpp",
        "BulletDynamics/Dynamics/btRigidBody.cpp",
        "BulletDynamics/Dynamics/btSimpleDynamicsWorld.cpp",
        "BulletDynamics/Dynamics/Bullet-C-API.cpp"
    )

    add_files(
        "BulletDynamics/Featherstone/btMultiBody.cpp",
        "BulletDynamics/Featherstone/btMultiBodyConstraint.cpp",
        "BulletDynamics/Featherstone/btMultiBodyConstraintSolver.cpp",
        "BulletDynamics/Featherstone/btMultiBodyDynamicsWorld.cpp",
        "BulletDynamics/Featherstone/btMultiBodyJointLimitConstraint.cpp",
        "BulletDynamics/Featherstone/btMultiBodyJointMotor.cpp",
        "BulletDynamics/Featherstone/btMultiBodyPoint2Point.cpp"
    )

    add_files(
        "BulletDynamics/MLCPSolvers/btDantzigLCP.cpp",
        "BulletDynamics/MLCPSolvers/btMLCPSolver.cpp",
        "BulletDynamics/Vehicle/btRaycastVehicle.cpp",
        "BulletDynamics/Vehicle/btWheelInfo.cpp"
    )

    add_files(
        "Extras/ConvexDecomposition/bestfit.cpp",
        "Extras/ConvexDecomposition/bestfitobb.cpp",
        "Extras/ConvexDecomposition/cd_hull.cpp",
        "Extras/ConvexDecomposition/cd_wavefront.cpp",
        "Extras/ConvexDecomposition/concavity.cpp",
        "Extras/ConvexDecomposition/ConvexBuilder.cpp",
        "Extras/ConvexDecomposition/ConvexDecomposition.cpp",
        "Extras/ConvexDecomposition/fitsphere.cpp",
        "Extras/ConvexDecomposition/float_math.cpp",
        "Extras/ConvexDecomposition/meshvolume.cpp",
        "Extras/ConvexDecomposition/planetri.cpp",
        "Extras/ConvexDecomposition/raytri.cpp",
        "Extras/ConvexDecomposition/splitplane.cpp",
        "Extras/ConvexDecomposition/vlookup.cpp"
    )

    add_files(
        "Extras/GIMPACTUtils/btGImpactConvexDecompositionShape.cpp",
        "LinearMath/btAlignedAllocator.cpp",
        "LinearMath/btConvexHull.cpp",
        "LinearMath/btConvexHullComputer.cpp",
        "LinearMath/btGeometryUtil.cpp",
        "LinearMath/btPolarDecomposition.cpp",
        "LinearMath/btQuickprof.cpp",
        "LinearMath/btSerializer.cpp",
        "LinearMath/btVector3.cpp"
    )
target_end()