cmake_minimum_required(VERSION 3.20)

project(EzHEN C CXX ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(EZHEN_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(PROJECT_ROOT "${EZHEN_SOURCE_DIR}")
get_filename_component(EZHEN_ROOT "${EZHEN_SOURCE_DIR}/.." ABSOLUTE)

set(EZHEN_THIRD_PARTY_DIR "${EZHEN_ROOT}/third_party" CACHE PATH
	"Third-party dependency source directory")
set(EZHEN_COMMON_DIR "${EZHEN_SOURCE_DIR}/common")
set(EZHEN_PS5_STUB_DIR "${EZHEN_SOURCE_DIR}/platform/ps5/stubs")
set(EZHEN_GENERATED_INCLUDE_DIR "${CMAKE_BINARY_DIR}/generated/include")
set(EZHEN_VERSION_HEADER
	"${EZHEN_GENERATED_INCLUDE_DIR}/ez/version.h")

list(APPEND CMAKE_MODULE_PATH "${EZHEN_SOURCE_DIR}/cmake")
include(EzTarget)

# ---------------------------------------------------------------------------
# Artifact layout
#   ${CMAKE_BINARY_DIR}/bin  — ELFs (daemon, util, bootstrapper, EzHEN, …)
#   ${CMAKE_BINARY_DIR}/lib  — built static libs (libez_*, …)
# PS5 system-library stubs stay under source/platform/ps5/stubs.
# ---------------------------------------------------------------------------
set(EZHEN_OUT_BIN "${CMAKE_BINARY_DIR}/bin" CACHE PATH "ELF output directory")
set(EZHEN_OUT_LIB "${CMAKE_BINARY_DIR}/lib" CACHE PATH "Built static-lib output directory")

file(MAKE_DIRECTORY "${EZHEN_OUT_BIN}" "${EZHEN_OUT_LIB}")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${EZHEN_OUT_BIN}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${EZHEN_OUT_LIB}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${EZHEN_OUT_LIB}")

ez_define_base_targets()

# Re-evaluate Git state on every build. The script preserves the header mtime
# when the version is unchanged, so incremental compilation remains cheap.
add_custom_target(ez_version
	COMMAND "${CMAKE_COMMAND}"
		"-DREPO_ROOT=${EZHEN_ROOT}"
		"-DOUTPUT_FILE=${EZHEN_VERSION_HEADER}"
		-P "${EZHEN_SOURCE_DIR}/cmake/GenerateVersionHeader.cmake"
	BYPRODUCTS "${EZHEN_VERSION_HEADER}"
	COMMENT "Generating EzHEN build version"
	VERBATIM
)

# Shared vendored C/common helpers compiled once instead of per-consumer.
set(_ez_cjson_src "${EZHEN_THIRD_PARTY_DIR}/cjson/cJSON.cpp")
set_source_files_properties("${_ez_cjson_src}" PROPERTIES
	LANGUAGE C
	COMPILE_OPTIONS "-Wno-unreachable-code-generic-assoc"
)
add_library(ez_cjson STATIC "${_ez_cjson_src}")
ez_configure_library(ez_cjson C_STANDARD 11)
target_include_directories(ez_cjson PUBLIC
	"${EZHEN_THIRD_PARTY_DIR}/cjson"
)

add_library(ez_elfldr_remote STATIC
	"${EZHEN_COMMON_DIR}/elfldr_remote.c"
)
ez_configure_library(ez_elfldr_remote C_STANDARD 11)
target_compile_options(ez_elfldr_remote PRIVATE
	$<$<CONFIG:Release>:-Os -DNDEBUG>
)

add_library(ez_x64_reloc STATIC
	"${EZHEN_SOURCE_DIR}/libez_detour/source/hde64.cpp"
	"${EZHEN_SOURCE_DIR}/libez_detour/source/x64_relocator.cpp"
)
ez_configure_library(ez_x64_reloc C_STANDARD 11 CXX_STANDARD 20 NO_EXCEPTIONS)
target_include_directories(ez_x64_reloc PUBLIC
	"${EZHEN_SOURCE_DIR}/libez_detour/include"
)

# Core libraries
add_subdirectory(libez_platform)
add_subdirectory(libez_proc)
add_subdirectory(libez_ready)
add_subdirectory(libez_settings)
add_subdirectory(libez_ipc)
add_subdirectory(libez_conflict)
add_subdirectory(libez_payload)
add_subdirectory(libez_rtld)
add_subdirectory(libez_detour)
add_subdirectory(libez_fps)
add_subdirectory(libez_lifecycle)
add_subdirectory(libez_patch)
add_subdirectory(libez_elfldr)
add_subdirectory(libez_sprx)
add_subdirectory(libNineS)

# Executables & payloads
add_subdirectory(ez_elfldr_server)
add_subdirectory(shellui)
add_subdirectory(util)
add_subdirectory(daemon)
add_subdirectory(bootstrapper)
add_subdirectory(unpacker)
