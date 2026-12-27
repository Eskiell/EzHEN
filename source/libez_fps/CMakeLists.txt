add_library(ez_fps STATIC
  source/fps_formula.cpp
  source/fps_dce.cpp
  source/fps_agc.cpp
  source/fps_publish.cpp
  source/fps_bc.cpp
)
ez_configure_library(ez_fps C_STANDARD 11 CXX_STANDARD 20 NO_EXCEPTIONS)
target_include_directories(ez_fps PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(ez_fps PUBLIC ez_proc ez_rtld ez_x64_reloc PRIVATE ez_platform)
