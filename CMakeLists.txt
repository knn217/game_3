cmake_minimum_required(VERSION 3.13)

# Setup settings
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fmodules")
set(CMAKE_SKIP_RPATH TRUE)  # Prevents CMake from setting any RPATH
set(SHARED_LIB_GODOT "gdgame")

if(WIN32)
    #add_compile_options(-fsanitize=address)
endif(WIN32)

project(${SHARED_LIB_GODOT})

# Add dependencies
include(FetchContent)
FetchContent_Declare(sdl
    # GIT_REPOSITORY https://github.com/knn217/SDL.git
    # GIT_TAG        f1a7a64eb444f05b358afe7e766692c78926d1b6
    SOURCE_DIR     ${CMAKE_SOURCE_DIR}/../SDL
)
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        1bcc23ef123869240971427902b32109c8157e24
)
# FetchContent_Declare(bgfx
#     GIT_REPOSITORY https://github.com/bkaradzic/bgfx.git
#     GIT_TAG        4cec34f4a1233ce23c7df5ebd84b55515cf9112a
# )
# FetchContent_Declare(bx
#     GIT_REPOSITORY https://github.com/bkaradzic/bx.git
#     GIT_TAG        36ad6131f4d292f62db64236d1d7f9f70eb26b13
# )
FetchContent_Declare(flatbuffers
    GIT_REPOSITORY https://github.com/google/flatbuffers.git
    GIT_TAG        8914d06ab7123167424438cf293bb349833bcb7d
)
FetchContent_Declare(glaze
    GIT_REPOSITORY https://github.com/stephenberry/glaze.git
    GIT_TAG        ddea99c503ac4578cf556e2f6ac0b64e0d9d470f
)
FetchContent_Declare(mio
    GIT_REPOSITORY https://github.com/vimpunk/mio.git
    GIT_TAG        8b6b7d878c89e81614d05edca7936de41ccdd2da
)
FetchContent_Declare(thread-pool
    GIT_REPOSITORY https://github.com/bshoshany/thread-pool.git
    GIT_TAG        bd4533f1f70c2b975cbd5769a60d8eaaea1d2233
)
FetchContent_Declare(entt
    GIT_REPOSITORY https://github.com/skypjack/entt.git
    GIT_TAG        e08302e169690a40500fe6547209fa82f17f913e
)
FetchContent_Declare(ordered-map
    GIT_REPOSITORY https://github.com/Tessil/ordered-map.git
    GIT_TAG        3f7ee9abc68ce35047250f3723d7760a5362481e
)

# Set custom args for dependencies
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)

# Make dependencies avalable
FetchContent_MakeAvailable(
    sdl
    imgui
    # bgfx
    # bx
    flatbuffers
    glaze
    mio
    thread-pool
    entt
    ordered-map
)

file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS 
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
    )
file(GLOB_RECURSE PROJECT_MODULES CONFIGURE_DEPENDS 
    "${CMAKE_SOURCE_DIR}/src/*.cppm"
    )
set(DEP_IMGUI_SOURCES 
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlgpu3.cpp
    )

add_executable(${PROJECT_NAME}
    ${PROJECT_SOURCES}
    ${DEP_IMGUI_SOURCES}
    )
target_sources(${PROJECT_NAME} PRIVATE
    FILE_SET modules TYPE CXX_MODULES
        FILES ${PROJECT_MODULES}
    )
target_compile_definitions(${PROJECT_NAME} PRIVATE
    IMGUI_DISABLE_DEFAULT_FONT
    )

# Run flatc before building
add_subdirectory(${CMAKE_SOURCE_DIR}/src/language)
add_dependencies(${PROJECT_NAME} language_fbs)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$(Configuration)")

# properties
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        # VS_DPI_AWARE "PerMonitor"                                           # Change DPI awareness in Windows
        # VS_DEBUGGER_WORKING_DIRECTORY "$(ProjectDir)/$(Configuration)"      # Set dir for Visual Studio
        CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$(Configuration)"  # Allow dynamic lib to link with static dependencies
    )
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$(Configuration)")
elseif(UNIX)
    find_package(X11)
    string(APPEND LINK_PATHS " -Wl,-rpath,$ORIGIN/lib")
    set_target_properties(${PROJECT_NAME} PROPERTIES
        LINK_FLAGS ${LINK_PATHS} # executable look for shared libraries in custom directory
    )
endif()
set_target_properties(${PROJECT_NAME} PROPERTIES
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
    OUTPUT_NAME ${PROJECT_NAME}.${CMAKE_SYSTEM_NAME}.$<CONFIG>.${CMAKE_SYSTEM_PROCESSOR}
)

# include
target_include_directories(${PROJECT_NAME} PRIVATE 
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/utils

    ${sdl_SOURCE_DIR}/include
    ${imgui_SOURCE_DIR}
    # ${bgfx_SOURCE_DIR}/include
    # ${bgfx_SOURCE_DIR}/3rdparty/dear-imgui
    # ${bx_SOURCE_DIR}/include
    ${glaze_SOURCE_DIR}/include
    ${flatbuffers_SOURCE_DIR}/include
    ${mio_SOURCE_DIR}/include
    ${entt_SOURCE_DIR}/src
    ${ordered-map_SOURCE_DIR}/include
)

# link libs
target_link_libraries(${PROJECT_NAME} PRIVATE
        SDL3::SDL3-static
)
