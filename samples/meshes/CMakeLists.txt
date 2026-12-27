add_sample(meshes src/brep_min.h)

target_include_directories(meshes PRIVATE
    "${PROJECT_BINARY_DIR}/include/opencascade"
    "${PROJECT_BINARY_DIR}/external/OCCT/include/opencascade"
)
target_link_libraries(meshes PRIVATE 
    TKernel
    TKMath
    TKG2d
    TKG3d
    TKBRep
    TKGeomBase
    TKG2d
    TKGeomAlgo
    TKTopAlgo
    TKMesh
    TKDESTEP
)
