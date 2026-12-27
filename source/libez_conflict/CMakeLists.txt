# Foreign payload conflict detection (process-name strategies)

add_library(ez_conflict STATIC source/conflict.c)
ez_configure_library(ez_conflict C_STANDARD 11)
target_include_directories(ez_conflict PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(ez_conflict PUBLIC ez_proc)
