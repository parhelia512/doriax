add_library(mruby STATIC amalgam/mruby.c)

target_include_directories(mruby PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(mruby PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    POSITION_INDEPENDENT_CODE YES
)

if(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(mruby PRIVATE /bigobj /utf-8)
    target_compile_definitions(mruby PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(mruby PRIVATE m)
endif()
