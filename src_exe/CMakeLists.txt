cmake_minimum_required(VERSION 3.13)

# Setup settings
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_SKIP_RPATH TRUE)  # Prevents CMake from setting any RPATH
set(GAME_EXE "game_alpha")

add_executable(${GAME_EXE})
target_sources(${GAME_EXE} PRIVATE
    FILE_SET modules TYPE CXX_MODULES
        BASE_DIRS ${CMAKE_SOURCE_DIR} # Base dir is assumed to be at this CMakeLists.txt if not set
        FILES ${PROJECT_MODULES}
    )
target_sources(${GAME_EXE} PRIVATE
    ${PROJECT_SOURCES}
    ${DEP_SOURCES}
    ${CMAKE_SOURCE_DIR}/src_exe/main.cpp
    )
target_compile_definitions(${GAME_EXE} PRIVATE
    ${DEP_DEFINITIONS}
    )
target_compile_options(${GAME_EXE} PRIVATE
    # -Werror
    )

# Generate language flatbuf with flatc before building this target
add_dependencies(${GAME_EXE} language_fbs) # Add dependency to ensure flatc generate header before building ${GAME_EXE}
add_dependencies(${GAME_EXE} slangc_header) # Add dependency to ensure slangc generate header before building ${GAME_EXE}

# include
target_include_directories(${GAME_EXE} PRIVATE 
    ${DEP_INCLUDE_DIRS}
)

# link libs
target_link_libraries(${GAME_EXE} PRIVATE
    ${DEP_TARGETS}
)

# properties
set_target_properties(${GAME_EXE} PROPERTIES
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
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<0:>
    # This option tells CMake to place the shared library for the target in the specified directory.
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<0:>
    # This option tells CMake to place the runtime library for the target in the specified directory.
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<0:>
    # This option tells CMake to place the program database (PDB) file for the target in the specified directory. 
    # The PDB file contains debugging information for the target.
    CMAKE_PDB_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<0:>
    # This option tells CMake to place the compile-time PDB file for the target in the specified directory.
    # The compile-time PDB file contains debugging information that can be used to debug the target while it is being built.
    CMAKE_COMPILE_PDB_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<0:>
    # These options format the output name.
    OUTPUT_NAME ${GAME_EXE}.${CMAKE_SYSTEM_NAME}.$<CONFIG>.${CMAKE_SYSTEM_PROCESSOR}
)
