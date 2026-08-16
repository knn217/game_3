cmake_minimum_required(VERSION 3.30...4.4)

# either set the experimental gate here or via CLI
if( NOT CMAKE_EXPERIMENTAL_CXX_IMPORT_STD )
    if( ${CMAKE_VERSION} VERSION_GREATER_EQUAL 4.4 )
        set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD f35a9ac6-8463-4d38-8eec-5d6008153e7d)
    elseif( ${CMAKE_VERSION} VERSION_GREATER_EQUAL 4.3 )
        set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD 451f2fe2-a8a2-47c3-bc32-94786d8fc91b)
    elseif( ${CMAKE_VERSION} VERSION_GREATER_EQUAL 4.2 )
        set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD d0edc3af-4c50-42ea-a356-e2862fe7a444)
    elseif( ${CMAKE_VERSION} VERSION_GREATER_EQUAL 4.0 )
        set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD 1942b4fa-b2c5-4546-9385-83f254070067)
	elseif( ${CMAKE_VERSION} VERSION_GREATER_EQUAL 3.30 )
        set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD 0e5b6991-d74f-4b3d-a41c-cf096e0b2508)
    endif()
endif()

# =================================================================================
# Call project here, ${CMAKE_SOURCE_DIR} will point to this dir
project(game_3)

# Setup settings
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
# Include toolchain files to find packages
# include(${CMAKE_SOURCE_DIR}/build/conan/conandeps_legacy.cmake)
# include(${CMAKE_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake)
find_package(GameNetworkingSockets REQUIRED)
find_package(FlatBuffers REQUIRED)
find_package(Vulkan REQUIRED)
find_package(volk REQUIRED)
find_package(vk-bootstrap REQUIRED)
find_package(VulkanHeaders REQUIRED)
find_package(fastgltf REQUIRED)

# Ignore legacy syntax
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fmodules")
set(CMAKE_SKIP_RPATH TRUE)  # Prevents CMake from setting any RPATH

if(UNIX)
    add_compile_definitions(register=)
elseif(WIN32)
    #add_compile_options(-fsanitize=address)
endif(WIN32)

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
    GIT_TAG        2445d735f4e9853dadb1b7ac84fdec48788eecbb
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
FetchContent_Declare(vma_hpp # Temporary: use fetchcontent to get vma hpp, since Vcpkg is not updated to version 3.4
    GIT_REPOSITORY https://github.com/YaaZ/VulkanMemoryAllocator-Hpp.git
    GIT_TAG        d3787b02e7cb22014531ac641a0984bd4d3758d2 # v3.4.0
)
FetchContent_Declare(tinygltf # Temporary: use fetchcontent to get vma hpp, since Vcpkg is not updated to version 3.4
    GIT_REPOSITORY https://github.com/syoyo/tinygltf.git
    GIT_TAG        0d9ce1a9561688c6c6e7471430d15a50a0b15f1a # v3.0.1
)

# Set custom args for dependencies
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_JACK OFF CACHE BOOL "" FORCE) # Super Collider enables JACK, need to turn off sor SDL build
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE) # SDL mixer use this option to build static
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
    sdl_mixer
    imgui
    glm
    glaze
    mio
    thread-pool
    entt
    ordered-map
    hlslpp
    # cycfi_q
    tonic
    subprocess
    vma_hpp
    tinygltf
    # input_lite
    # googletest
)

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

# =================================================================================
# manually create vulkan-hpp module target if it was not previously provided
# if( NOT TARGET Vulkan::HppModule )
#     add_library( Vulkan-HppModule OBJECT )
#     add_library( Vulkan::HppModule ALIAS Vulkan-HppModule )
#     target_sources( Vulkan-HppModule PUBLIC
#         FILE_SET CXX_MODULES
#         BASE_DIRS ${Vulkan_INCLUDE_DIR}
#         FILES
#             ${Vulkan_INCLUDE_DIR}/vulkan/vulkan.cppm
#             ${Vulkan_INCLUDE_DIR}/vulkan/vulkan_video.cppm)
#     target_compile_features( Vulkan-HppModule PUBLIC cxx_std_23 )
#     set_target_properties( Vulkan-HppModule PROPERTIES CXX_MODULE_STD ON )
#     target_include_directories( Vulkan-HppModule PUBLIC ${Vulkan_INCLUDE_DIR} )
# endif()

# =================================================================================
if(NOT TARGET language_fbs)
    set(SCHEMA ${CMAKE_SOURCE_DIR}/src/language/language.fbs)
    set(GEN_DIR   ${CMAKE_SOURCE_DIR}/src/language/generated/)
    set(GEN_HEADER ${GEN_DIR}/language_generated.h)

    if(UNIX)
        set(FLATC_EXE ${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/tools/flatbuffers/flatc)
    elseif(WIN32)
        set(FLATC_EXE ${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/tools/flatbuffers/flatc.exe)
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
    add_custom_target(language_fbs DEPENDS ${GEN_HEADER})
    message("Generated flatc header")
endif()
# =================================================================================
if(NOT TARGET slangc_header)
    file(GLOB_RECURSE SLANG_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_SOURCE_DIR}/shaders/bind_*.slang
        )
    # Print the list of matched files during CMake configuration
    message(STATUS "Matched Slang sources: ${SLANG_SOURCES}")
    set(GEN_DIR   ${CMAKE_SOURCE_DIR}/src/shader/)
    set(GEN_HEADER ${GEN_DIR}/shader_structs.hpp)

    if(UNIX)
        set(SLANGC_EXE ${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/tools/shader-slang/slangc)
    elseif(WIN32)
        set(SLANGC_EXE ${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/tools/shader-slang/slangc.exe)
    endif()
    add_custom_command(
        OUTPUT ${GEN_HEADER}
        COMMAND ${SLANGC_EXE}
                ${SLANG_SOURCES}
                -I ${CMAKE_SOURCE_DIR}/shaders/include
                -target hpp
                -o ${GEN_HEADER}
        DEPENDS ${SLANG_SOURCES}
        COMMENT "Generating unified shader_structs.hpp from Slang sources"
        VERBATIM
    )
    add_custom_target(slangc_header DEPENDS ${GEN_HEADER})
    message("Generated slangc header")
endif()
# =================================================================================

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
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
    ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
    ${tinygltf_SOURCE_DIR}/tiny_gltf_v3.c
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
    ${vma_hpp_SOURCE_DIR}/include
    ${tinygltf_SOURCE_DIR}
    )

set(DEP_TARGETS 
    # cycfi::infra
    Tonic
    SDL3::SDL3-static
    SDL3_mixer-static
    GameNetworkingSockets::static
    Vulkan::Vulkan
    volk::volk
    vk-bootstrap::vk-bootstrap
    # Vulkan::HppModule
    # VulkanMemoryAllocator-Hpp::VulkanMemoryAllocator-HppModule
    fastgltf::fastgltf
    )

set(DEP_DEFINITIONS 
    IMGUI_DISABLE_DEFAULT_FONT
    VK_NO_PROTOTYPES
    VULKAN_HPP_NO_EXCEPTIONS
    TINYGLTF3_ENABLE_FS
    )

    # Add subdirectories at the end, so that they can detect the fetched contents
add_subdirectory(${CMAKE_SOURCE_DIR}/src_exe)
# add_subdirectory(${CMAKE_SOURCE_DIR}/src_test)
