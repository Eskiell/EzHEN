add_library(ez_proc STATIC
  source/proc.cpp
  source/ucred.cpp
  source/proc_query.cpp
  source/proc_dmap.cpp
)
ez_configure_library(ez_proc C_STANDARD 11 CXX_STANDARD 20 NO_EXCEPTIONS)
target_include_directories(ez_proc PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(ez_proc PRIVATE ez_platform)
