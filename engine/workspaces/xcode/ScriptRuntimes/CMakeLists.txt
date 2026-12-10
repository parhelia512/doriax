cmake_minimum_required(VERSION 3.20)
project(DoriaxScriptRuntimes LANGUAGES C)

set(DORIAX_LIBS "${CMAKE_CURRENT_SOURCE_DIR}/../../../libs")
add_subdirectory("${DORIAX_LIBS}/pocketpy" pocketpy)
add_subdirectory("${DORIAX_LIBS}/mruby" mruby)
