add_subdirectory ("closest_point_on_plane")
add_subdirectory ("camera_handedness")
add_subdirectory ("camera_dolly_zoom")
add_subdirectory ("curves")
add_subdirectory ("trackball")

if(NOT EMSCRIPTEN)

add_subdirectory ("quaternion")
add_subdirectory ("meshes")
add_subdirectory ("boids")
add_subdirectory ("triangulation")

endif()