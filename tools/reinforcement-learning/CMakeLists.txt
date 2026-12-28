add_library(nanommo_rl_environment environment.cc)
target_link_libraries(nanommo_rl_environment PUBLIC nanommo_rl)

add_library(nanommo_rl_drawing drawing.cc)
target_link_libraries(nanommo_rl_drawing PUBLIC nanommo_rl raylib PRIVATE nanommo_glsl)

add_library(nanommo_rl_run_folder run_folder.cc)
target_link_libraries(nanommo_rl_run_folder PUBLIC nanommo_rl)

add_executable(nanommo_rl_view view.cc)
target_link_libraries(nanommo_rl_view PRIVATE nanommo_rl_drawing)

add_executable(nanommo_rl_wall wall.cc)
target_link_libraries(nanommo_rl_wall PRIVATE nanommo_rl_drawing nanommo_rl_run_folder)
# For the fonts.
add_dependencies(nanommo_rl_wall nanommo_client_assets)

add_executable(nanommo_rl_walk walk.cc)
target_link_libraries(nanommo_rl_walk PRIVATE nanommo_rl_environment)

add_executable(nanommo_rl_tools_tests run_folder_test.cc)
target_link_libraries(nanommo_rl_tools_tests PRIVATE nanommo_rl_run_folder GTest::gmock GTest::gtest_main)
target_compile_definitions(nanommo_rl_tools_tests PRIVATE
  NANOMMO_RL_POLICY="${CMAKE_CURRENT_SOURCE_DIR}/policy.json"
)
include(GoogleTest)
gtest_discover_tests(nanommo_rl_tools_tests)

# Training needs LibTorch, see the rl preset.
if(NANOMMO_RL_TRAINING)
  add_executable(nanommo_rl_train train.cc)
  target_link_libraries(nanommo_rl_train PRIVATE
    nanommo_rl_environment hne_training
  )
endif()
