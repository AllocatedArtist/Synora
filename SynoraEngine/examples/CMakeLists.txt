
add_executable(InputSystem input_system.cpp)
target_link_libraries(InputSystem PRIVATE SynoraEngine glfw)

add_executable(GLTest gl_test.cpp)
target_link_libraries(GLTest PRIVATE SynoraEngine glfw)

add_executable(GLTest2 gl_test2.cpp)
target_link_libraries(GLTest2 PRIVATE SynoraEngine assimp glfw)

add_executable(GLRenderTest gl_renderer.cpp)
target_link_libraries(GLRenderTest PRIVATE SynoraEngine glfw)

add_executable(LayerSystemTest layer_system_test.cpp)
target_link_libraries(LayerSystemTest PRIVATE SynoraEngine)

add_executable(PhaseSchedulerTest phase_scheduler_test.cpp)
target_link_libraries(PhaseSchedulerTest PRIVATE SynoraEngine)

add_executable(ApplicationLayerOrderTest application_layer_order_test.cpp)
target_link_libraries(ApplicationLayerOrderTest PRIVATE SynoraEngine glfw)

add_executable(ProceduralShapes procedural_shapes.cpp)
target_link_libraries(ProceduralShapes PRIVATE SynoraEngine glfw)
