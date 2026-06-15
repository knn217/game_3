cmake_minimum_required(VERSION 3.13)

# Setup settings
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
# Ignore legacy syntax
add_compile_definitions(register=)
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fmodules")
set(CMAKE_SKIP_RPATH TRUE)  # Prevents CMake from setting any RPATH

if(WIN32)
    #add_compile_options(-fsanitize=address)
endif(WIN32)

# =================================================================================
# External projects are for building binaries to use as tools -> only build release
include(ExternalProject)
ExternalProject_Add(spirv_cross
    GIT_REPOSITORY https://github.com/KhronosGroup/SPIRV-Cross.git
    GIT_TAG        bf6bb5ce3c9fb141127a7d3289ebaaef86d3b065
    INSTALL_COMMAND ""
    PREFIX         ${CMAKE_SOURCE_DIR}/build/external/spirv_cross/
    CMAKE_ARGS
        -DCMAKE_BUILD_TYPE=Release
        -DSPIRV_CROSS_ENABLE_C_API=ON
        -DSPIRV_CROSS_SHARED=ON
)
ExternalProject_Add(sdl3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        a962f40bbba175e9716557a25d5d7965f134a3d3
    INSTALL_COMMAND ""
    PREFIX         ${CMAKE_SOURCE_DIR}/build/external/sdl3/
    CMAKE_ARGS
        -DCMAKE_BUILD_TYPE=Release
        -DSDL_STATIC=OFF
        -DSDL_SHARED=ON
        -DSDL_TESTS=OFF
        -DSDL_EXAMPLES=OFF
)
set(sdl_shadercross_args)
if(WIN32)
    list(APPEND sdl_shadercross_args
        -DDirectXShaderCompiler_INCLUDE_PATH=${CMAKE_SOURCE_DIR}/build/external/dxc/inc/
        -DDirectXShaderCompiler_dxcompiler_BINARY=${CMAKE_SOURCE_DIR}/build/external/dxc/bin/x64/dxcompiler.dll
        -DDirectXShaderCompiler_dxil_BINARY=${CMAKE_SOURCE_DIR}/build/external/dxc/bin/x64/dxil.dll
        -DDirectXShaderCompiler_dxcompiler_LIBRARY=${CMAKE_SOURCE_DIR}/build/external/dxc/lib/x64/dxcompiler.lib
        -DDirectXShaderCompiler_dxil_LIBRARY=${CMAKE_SOURCE_DIR}/build/external/dxc/lib/x64/dxil.lib
    )
elseif(UNIX)
    list(APPEND sdl_shadercross_args
        -DDirectXShaderCompiler_INCLUDE_PATH=${CMAKE_SOURCE_DIR}/build/external/dxc/include/
        -DDirectXShaderCompiler_dxcompiler_LIBRARY=${CMAKE_SOURCE_DIR}/build/external/dxc/lib/libdxcompiler.so
        -DDirectXShaderCompiler_dxil_LIBRARY=${CMAKE_SOURCE_DIR}/build/external/dxc/lib/libdxil.so
    )
endif()
ExternalProject_Add(sdl_shadercross
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_shadercross.git
    GIT_TAG        7b7365a86611b2a7b6462e521cf1c43a037d0970
    INSTALL_COMMAND ""
    PREFIX         ${CMAKE_SOURCE_DIR}/build/external/sdl_shadercross/
    CMAKE_ARGS
        -DCMAKE_BUILD_TYPE=Release
        -DSDL3_DIR=${CMAKE_SOURCE_DIR}/build/external/sdl3/src/sdl3-build/
        -Dspirv_cross_c_shared_DIR=${CMAKE_SOURCE_DIR}/build/external/spirv_cross/src/spirv_cross-build/
        -DBUILD_SHARED_LIBS=OFF
        ${sdl_shadercross_args}
)
# ExternalProject_Add(protobuf
#     GIT_REPOSITORY https://github.com/protocolbuffers/protobuf.git
#     GIT_TAG        95200d61df624df66775b9e73d58a2a95c03b8fa
#     # INSTALL_COMMAND ""
#     PREFIX         ${CMAKE_SOURCE_DIR}/build/external/protobuf/
#     CMAKE_ARGS
#         -DCMAKE_BUILD_TYPE=Release
#         -DCMAKE_INSTALL_PREFIX=${CMAKE_SOURCE_DIR}/build/external/protobuf/install/
# )

# =================================================================================
# FetchContent is for adding dependencies the project build against -> same config as project
include(FetchContent)
FetchContent_Declare(sdl
    GIT_REPOSITORY https://github.com/knn217/SDL.git
    GIT_TAG        e1371dcd6d1320a701bd2236f4592692a610e982
    # SOURCE_DIR     ${CMAKE_SOURCE_DIR}/../SDL
)
FetchContent_Declare(sdl_mixer
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
    GIT_TAG        ca22a9892efe0aa965dbc44d81ec0d0f54722827
)
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        1bcc23ef123869240971427902b32109c8157e24
)
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        e7970a8b26732f1b0df9690f7180546f8c30e48e
)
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
FetchContent_Declare(hlslpp
    GIT_REPOSITORY https://github.com/redorav/hlslpp.git
    GIT_TAG        7934861842e159bdcfab01dce598e90317049113
)
# FetchContent_Declare(cycfi_q
#     GIT_REPOSITORY https://github.com/cycfi/q.git
#     GIT_TAG        5ecc5a416ee6621de0c96d11e711b76046d5ad9e
# )
FetchContent_Declare(tonic
    GIT_REPOSITORY https://github.com/knn217/Tonic.git
    GIT_TAG        e65e905994de7fc5effe7e2ea6c52688e8079bfb
)
FetchContent_Declare(subprocess
    GIT_REPOSITORY https://github.com/sheredom/subprocess.h.git
    GIT_TAG        b49c56e9fe214488493021017bf3954b91c7c1f5
)
FetchContent_Declare(input_lite
    GIT_REPOSITORY https://github.com/smasherprog/input_lite.git
    GIT_TAG        20dc7ad31df4d8d7b758d4cae6353626207ff4e6
)
FetchContent_Declare(googletest
    # Docuementation for CMake: https://google.github.io/googletest/quickstart-cmake.html
    URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
# FetchContent_Declare(concurrentqueue
#     GIT_REPOSITORY https://github.com/cameron314/concurrentqueue.git
#     GIT_TAG        593df78ec309be7a7b456b3334025ccade1d2d66
# )
FetchContent_Declare(atomic_queue
    GIT_REPOSITORY https://github.com/max0x7ba/atomic_queue.git
    GIT_TAG        bce850fdce9010db3111e79bfe45040d42c678b1
)

# Set custom args for dependencies
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_SHARED ON CACHE BOOL "" FORCE) # need this so SDL is marked as found
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_JACK OFF CACHE BOOL "" FORCE) # Super Collider enables JACK, need to turn off sor SDL build
set(FLATBUFFERS_INSTALL OFF CACHE BOOL "" FORCE)
set(FLATBUFFERS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FLATBUFFERS_BUILD_GRPCTEST OFF CACHE BOOL "" FORCE)
set(FLATBUFFERS_LIBCXX_WITH_CLANG ON CACHE BOOL "" FORCE)
set(Q_BUILD_IO OFF CACHE BOOL "" FORCE)
set(Q_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(Q_BUILD_TEST OFF CACHE BOOL "" FORCE)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
# Make dependencies avalable
FetchContent_MakeAvailable(
    sdl
    # sdl_mixer
    imgui
    glm
    flatbuffers
    glaze
    mio
    thread-pool
    entt
    ordered-map
    hlslpp
    # cycfi_q
    tonic
    subprocess
    input_lite
    googletest
)

set(SDL3_DIR ${sdl_BINARY_DIR} CACHE PATH "Path to installed SDL3" FORCE)
FetchContent_MakeAvailable(
    sdl_mixer
)

find_package(GameNetworkingSockets)

# # Fetch librats
# FetchContent_Declare(librats
#     GIT_REPOSITORY https://github.com/DEgITx/librats.git
#     GIT_TAG        675c52c3f0b443b560709dbcd9f5b5ca58bb5404
# )
# # Configure librats build options before making it available
# set(RATS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
# set(RATS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
# set(RATS_SHARED_LIBRARY OFF CACHE BOOL "" FORCE)
# set(RATS_STATIC_LIBRARY ON CACHE BOOL "" FORCE)
# FetchContent_MakeAvailable(librats)

# Fetch protbuf
FetchContent_Declare(protobuf
    GIT_REPOSITORY https://github.com/protocolbuffers/protobuf.git
    GIT_TAG        95200d61df624df66775b9e73d58a2a95c03b8fa
)
set(CMAKE_POSITION_INDEPENDENT_CODE ON CACHE BOOL "" FORCE)
# set(protobuf_INSTALL OFF CACHE BOOL "" FORCE)
set(protobuf_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(protobuf_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(protobuf_VERBOSE ON CACHE BOOL "" FORCE)

set(ABSL_PROPAGATE_CXX_STD ON CACHE BOOL "" FORCE)
set(ABSL_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(ABSL_BUILD_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(protobuf)

# Fetch gns
FetchContent_Declare(gns
    GIT_REPOSITORY https://github.com/ValveSoftware/GameNetworkingSockets.git
    GIT_TAG        517fff0cf6866ba163f4f016b0ef28f365c06c05
)
set(Protobuf_FOUND TRUE)
set(Protobuf_INCLUDE_DIR "${protobuf_SOURCE_DIR}/src")
set(Protobuf_LIBRARIES protobuf::libprotobuf)
set(BUILD_STATIC_LIB ON CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIB OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(gns)

# =================================================================================
# Create common functions
function(gen_language_flatbuf TARGET)
    set(SCHEMA ${CMAKE_SOURCE_DIR}/src/language/language.fbs)
    set(GEN_DIR   ${CMAKE_SOURCE_DIR}/src/language/generated/)
    set(GEN_HEADER ${GEN_DIR}/language_generated.h)

    if(UNIX)
        set(FLATC_EXE ${flatbuffers_BINARY_DIR}/flatc)
    elseif(WIN32)
        set(FLATC_EXE ${flatbuffers_BINARY_DIR}/flatc.exe)
    endif()
    add_custom_command(
        OUTPUT ${GEN_HEADER}
        COMMAND ${FLATC_EXE}
                --cpp
                -o ${GEN_DIR}
                ${SCHEMA}
        DEPENDS ${SCHEMA}
        COMMENT "Generating FlatBuffers for ${SCHEMA}"
    )
    # Add dependency to ensure faltc run before building the input TARGET
    if(NOT TARGET language_fbs)
        add_custom_target(language_fbs DEPENDS ${GEN_HEADER})
    endif()
    add_dependencies(${TARGET} language_fbs)
endfunction()

# =================================================================================
# Call project here, ${CMAKE_SOURCE_DIR} will point to this dir
project(game_3)


# Setup target source
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS 
    ${CMAKE_SOURCE_DIR}/src/*.cpp
    )
file(GLOB_RECURSE PROJECT_MODULES CONFIGURE_DEPENDS 
    ${CMAKE_SOURCE_DIR}/src/*.cppm
    ${thread-pool_SOURCE_DIR}/modules/*.cppm
    )
file(GLOB_RECURSE DEP_SOURCES CONFIGURE_DEPENDS  
    # ImGui
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlgpu3.cpp
    ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
    )

set(DEP_INCLUDE_DIRS 
    ${sdl_SOURCE_DIR}/include
    ${sdl_mixer_SOURCE_DIR}/include
    ${imgui_SOURCE_DIR}
    ${glm_SOURCE_DIR}
    ${glaze_SOURCE_DIR}/include
    ${flatbuffers_SOURCE_DIR}/include
    ${mio_SOURCE_DIR}/include
    ${entt_SOURCE_DIR}/src
    ${ordered-map_SOURCE_DIR}/include
    ${hlslpp_SOURCE_DIR}/include
    # ${cycfi_q_SOURCE_DIR}/q_lib/include
    ${tonic_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/shaders/include
    ${thread-pool_SOURCE_DIR}/include
    ${gns_SOURCE_DIR}/include
    ${subprocess_SOURCE_DIR}
    )

set(DEP_TARGETS 
    # cycfi::infra
    Tonic
    SDL3::SDL3-static
    SDL3_mixer-static
    GameNetworkingSockets::static
    )

add_dependencies(sdl_mixer sdl)
add_dependencies(sdl_shadercross sdl3)
add_dependencies(sdl_shadercross spirv_cross)

# Add subdirectories at the end, so that they can detect the fetched contents
add_subdirectory(${CMAKE_SOURCE_DIR}/src_exe)
add_subdirectory(${CMAKE_SOURCE_DIR}/src_test)
