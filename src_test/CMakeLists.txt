cmake_minimum_required(VERSION 3.13)

# Setup settings
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_SKIP_RPATH TRUE)  # Prevents CMake from setting any RPATH
set(TEST_EXE "test_alpha")

file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS 
    ${CMAKE_SOURCE_DIR}/src_test/*.cpp
    )
file(GLOB_RECURSE TEST_MODULES CONFIGURE_DEPENDS 
    ${CMAKE_SOURCE_DIR}/src_test/*.cppm
    )

add_executable(${TEST_EXE})
target_sources(${TEST_EXE} PRIVATE
    FILE_SET modules TYPE CXX_MODULES
        BASE_DIRS ${CMAKE_SOURCE_DIR} # Base dir is assumed to be at this CMakeLists.txt if not set
        FILES ${PROJECT_MODULES} ${TEST_MODULES}
    )
target_sources(${TEST_EXE} PRIVATE
    ${PROJECT_SOURCES}
    ${DEP_IMGUI_SOURCES}
    ${TEST_SOURCES}
    )
target_compile_definitions(${TEST_EXE} PRIVATE
    IMGUI_DISABLE_DEFAULT_FONT
    )

add_dependencies(sdl_shadercross sdl3)
add_dependencies(sdl_shadercross spirv_cross)
add_dependencies(${TEST_EXE} sdl_shadercross)
# Generate language flatbuf with flatc before building this target
gen_language_flatbuf(${TEST_EXE})

# properties
set_target_properties(${TEST_EXE} PROPERTIES
    # This option tells CMake to generate position-independent code (PIC). 
    # PIC code can be loaded and executed at any address in memory. 
    # This is necessary when building shared/dynamic libraries.
    POSITION_INDEPENDENT_CODE ON
    # This option tells CMake to export the compile commands for the target. 
    # This can be useful for debugging and profiling purposes.
    CMAKE_EXPORT_COMPILE_COMMANDS ON
    # This option tells CMake to enable interprocedural optimization for the target. 
    # This can improve the performance of the target by optimizing code across multiple functions.
    CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON
    # This option tells CMake to place the static library archive for the target in the specified directory.
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin_test/$<0:>
    # This option tells CMake to place the shared library for the target in the specified directory.
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin_test/$<0:>
    # This option tells CMake to place the runtime library for the target in the specified directory.
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin_test/$<0:>
    # This option tells CMake to place the program database (PDB) file for the target in the specified directory. 
    # The PDB file contains debugging information for the target.
    CMAKE_PDB_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin_test/$<0:>
    # This option tells CMake to place the compile-time PDB file for the target in the specified directory.
    # The compile-time PDB file contains debugging information that can be used to debug the target while it is being built.
    CMAKE_COMPILE_PDB_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin_test/$<0:>
    # These options format the output name.
    OUTPUT_NAME ${TEST_EXE}.${CMAKE_SYSTEM_NAME}.$<CONFIG>.${CMAKE_SYSTEM_PROCESSOR}
)

# include
target_include_directories(${TEST_EXE} PRIVATE 
    ${sdl_SOURCE_DIR}/include
    ${imgui_SOURCE_DIR}
    ${glm_SOURCE_DIR}
    ${glaze_SOURCE_DIR}/include
    ${flatbuffers_SOURCE_DIR}/include
    ${mio_SOURCE_DIR}/include
    ${entt_SOURCE_DIR}/src
    ${ordered-map_SOURCE_DIR}/include
    ${thread-pool_SOURCE_DIR}/include
    ${gns_SOURCE_DIR}/include
    ${googletest_SOURCE_DIR}/googletest/include
    ${input_lite_SOURCE_DIR}/include
)

if(APPLE)
    find_library(corefoundation_lib CoreFoundation)
    find_library(cocoa_lib Cocoa)
    set(INPUT_LITE_PLATFORM_LIBS ${corefoundation_lib} ${cocoa_lib})
else()
    find_package(X11 REQUIRED)
    if(!X11_XTest_FOUND)
        message(FATAL_ERROR "X11 extensions are required, but not found!")
    endif()
    if(!X11_Xfixes_LIB)
        message(FATAL_ERROR "X11 fixes extension is required, but not found!")
    endif()
    find_package(Threads REQUIRED)
    set(INPUT_LITE_PLATFORM_LIBS
        ${X11_LIBRARIES}
        ${X11_Xfixes_LIB}
        ${X11_XTest_LIB}
        ${CMAKE_THREAD_LIBS_INIT}
    )
endif()

# link libs
target_link_libraries(${TEST_EXE} PRIVATE
    SDL3::SDL3-static
    GameNetworkingSockets::static
    GTest::gtest_main
    input_lite
    ${INPUT_LITE_PLATFORM_LIBS}
)

# gtest_discover_tests(hello_test)
