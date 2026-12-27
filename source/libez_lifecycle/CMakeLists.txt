add_library(ez_lifecycle STATIC
  source/app_lifecycle.cpp
  source/kqueue_reactor.cpp
)
ez_configure_library(ez_lifecycle CXX_STANDARD 20 NO_EXCEPTIONS)
target_include_directories(ez_lifecycle PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
