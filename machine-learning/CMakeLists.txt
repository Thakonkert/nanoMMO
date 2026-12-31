add_library(nanommo_rl_walker
  body.cc
  bone_hound.cc
  creature.cc
  gait.cc
  observation.cc
  policy.cc
  skeleton.cc
  spider.cc
  walker.cc
)
target_include_directories(nanommo_rl_walker PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(nanommo_rl_walker PUBLIC
  mujoco::mujoco hne_core nlohmann_json::nlohmann_json absl::check absl::inlined_vector
  absl::no_destructor
)

add_library(nanommo_rl_environment environment.cc)
target_link_libraries(nanommo_rl_environment PUBLIC nanommo_rl_walker)

add_library(nanommo_rl_drawing drawing.cc)
target_link_libraries(nanommo_rl_drawing PUBLIC nanommo_rl_walker raylib PRIVATE nanommo_glsl)

add_library(nanommo_rl_run_folder run_folder.cc)
target_link_libraries(nanommo_rl_run_folder PUBLIC nanommo_rl_walker)

add_executable(nanommo_rl_view view.cc)
target_link_libraries(nanommo_rl_view PRIVATE nanommo_rl_drawing)

add_executable(nanommo_rl_wall wall.cc)
target_link_libraries(nanommo_rl_wall PRIVATE nanommo_rl_drawing nanommo_rl_run_folder)
# For the fonts.
add_dependencies(nanommo_rl_wall nanommo_client_assets)

add_executable(nanommo_rl_walk walk.cc)
target_link_libraries(nanommo_rl_walk PRIVATE nanommo_rl_environment)

add_executable(nanommo_rl_tests
  body_test.cc
  environment_test.cc
  gait_test.cc
  policy_test.cc
  run_folder_test.cc
)
target_link_libraries(nanommo_rl_tests PRIVATE
  nanommo_rl_environment nanommo_rl_run_folder GTest::gmock GTest::gtest_main
)
target_compile_definitions(nanommo_rl_tests PRIVATE
  NANOMMO_RL_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}"
)
include(GoogleTest)
gtest_discover_tests(nanommo_rl_tests PROPERTIES LABELS machine-learning)

# What the presets build.
add_custom_target(nanommo_rl DEPENDS
  nanommo_rl_view nanommo_rl_wall nanommo_rl_walk nanommo_rl_tests
)

if(NANOMMO_TRAINING)
  add_executable(nanommo_rl_train train.cc)
  target_link_libraries(nanommo_rl_train PRIVATE
    nanommo_rl_environment hne_training
  )
  add_dependencies(nanommo_rl nanommo_rl_train)
endif()
