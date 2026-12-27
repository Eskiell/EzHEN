add_library(ez_rtld STATIC source/rtld_inspector.cpp)
ez_configure_library(ez_rtld C_STANDARD 11 CXX_STANDARD 20)
target_include_directories(ez_rtld PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(ez_rtld PUBLIC ez_platform)
