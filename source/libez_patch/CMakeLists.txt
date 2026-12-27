add_library(ez_patch STATIC
  source/cheat_file_model.c
  source/cheat_applier.cpp
  source/patch_engine.cpp
  source/target_coordinator.cpp
)
ez_configure_library(ez_patch C_STANDARD 11 CXX_STANDARD 20)
target_include_directories(ez_patch PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(ez_patch PUBLIC ez_platform)
