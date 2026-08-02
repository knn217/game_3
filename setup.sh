#!/bin/bash

SCRIPTDIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )

CMAKE_CONFIG=Debug
BUILD=false
LOG_LEVEL=STATUS
UPDATE_PACKAGE=false
RUN=false
TEST=false
JOBS=1

URL_NOTO_REGULAR="https://github.com/notofonts/noto-fonts/raw/main/hinted/ttf/NotoSans/NotoSans-Regular.ttf"

main(){
    parse "$@"
    set_config
    choices
    setup_env_linux
    setup_env_windows
    # setup_conan
    setup_vcpkg
    # download_external_tools
    # build_chuck
    build $CMAKE_CONFIG $SCRIPTDIR build
    compile_shaders
    compile_csound
    copy_resources
    update_package_struct
    validate_package_struct
    run
    # test
    choices
}

parse(){
    local SHORT_OPTS="
    c:
    b
    v
    u
    r
    t
    j:
    "
    local LONG_OPTS="
    config:,
    build,
    verbose,
    update,
    run,
    test,
    jobs:
    "
    local TEMP=$(getopt \
        -o "$SHORT_OPTS" \
        --long "$LONG_OPTS" \
        -n 'setup' -- "$@")

    if [ $? != 0 ] ; then echo "Terminating..." >&2 ; exit 1 ; fi

    # Note the quotes around '$TEMP': they are essential!
    eval set -- "$TEMP"
    echo "$@"

    while true; do
        case "$1" in 
            -c | --config )  CMAKE_CONFIG="$2"; shift 2 ;;
            -b | --build )   BUILD=true; shift ;;
            -v | --verbose ) LOG_LEVEL=VERBOSE; shift ;;
            -u | --update )  UPDATE_PACKAGE=true; shift ;;
            -r | --run )     RUN=true; shift ;;
            -t | --test )    TEST=true; shift ;;
            -j | --jobs )    JOBS="$2"; shift 2 ;;
            -- ) shift; break ;;
            * ) break ;;
        esac
    done

    # Validate
    case "$CMAKE_CONFIG" in
        Debug|Release ) break ;; # valid
        * )             echo "Invalid CMAKE_CONFIG: $CMAKE_CONFIG" >&2; exit 1 ;;
    esac
}

choices(){
    echo "================="
    echo "OS:               $OSTYPE"
    echo "CMAKE_CONFIG:     $CMAKE_CONFIG"
    echo "BUILD:            $BUILD"
    echo "LOG_LEVEL:        $LOG_LEVEL"
    echo "UPDATE_PACKAGE:   $UPDATE_PACKAGE"
    echo "RUN:              $RUN"
    echo "TEST:             $TEST"
    echo "JOBS:             $JOBS"
    echo "================="
}

setup_env_linux(){
    if [ "$OSTYPE" != "linux-gnu" ]; then
        return
    fi
    if ! dpkg -s "clang-21" >/dev/null 2>&1; then
        echo "Removing all LLVM"
        # 1. Purge everything, explicitly including lld and the runtime libraries
        sudo apt purge "*clang*" "llvm*" "*lldb*" "*lld*" # "libllvm*"
        # 2. Force apt to scrub any loose dependencies left behind 
        sudo apt autoremove --purge -y
        # 3. Clean up the alternative links so they don't break your future install
        sudo update-alternatives --remove-all clang 2>/dev/null
        sudo update-alternatives --remove-all llvm-config 2>/dev/null
        # 4. Remove the repository file so old versions don't conflict later
        sudo rm -f /etc/apt/sources.list.d/archive_uri-http_apt_llvm_org_*.list
        sudo rm -f /etc/apt/sources.list.d/llvm*.list
        echo "Installing LLVM 21"
        wget https://apt.llvm.org/llvm.sh
        chmod +x llvm.sh
        sudo ./llvm.sh 21 all
        # or  "sudo ./llvm.sh all" for latest
        rm -rf ./llvm.sh
    else
        echo "LLVM 21 already installed"
    fi
    local packages=(
        # Utilities
        tree
        # Clang
        ninja-build clang clang-tools
        libc++-dev libc++abi-dev
        # STD as c++ 20 module
        # gcc-15 g++-15 libstdc++-15-dev
        # SDL dependencies for ubuntu
        build-essential git make
        # cmake # This one is outdated on Ubuntu 24, use a custom build install instead
        pkg-config ninja-build gnome-desktop-testing libasound2-dev libpulse-dev
        libaudio-dev libfribidi-dev
        # For Vcpkg, install the default package of the current Ubuntu version
        python3-venv
        # For Vcpkg:SDL-shadercross:libxcrypt
        autoconf autoconf-archive automake libtool
        # libjack-dev (required by SDL but conflict with jack2 by chuck)
        libsndio-dev libx11-dev libxext-dev
        libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev
        libxkbcommon-dev libdrm-dev libgbm-dev libgl1-mesa-dev libgles2-mesa-dev
        libegl1-mesa-dev libdbus-1-dev libibus-1.0-dev libudev-dev libthai-dev
        libpipewire-0.3-dev libwayland-dev libdecor-0-dev liburing-dev
        # libprotobuf-dev protobuf-compiler # these 2 can have mismatched versions
        # For installing conan without venv
        # pipx
        # For audio creation
        csound csoundqt
        supercollider # Try supercollider too
        pipewire-jack # supercollider IDE need this audio BE to make sound, please execute with this BE: "pw-jack scide" (no need this BE if only for rendering into .wav)
        build-essential bison flex libsndfile1-dev libasound2-dev libpulse-dev libjack-jackd2-dev # for building chuck
    )
    for pkg in "${packages[@]}"; do
        if ! dpkg -s "$pkg" >/dev/null 2>&1; then
            echo "Installing $pkg..."
            sudo apt install -y "$pkg"
        else
            echo "$pkg already installed"
        fi
    done
    # Install conan in isolated env with pipx
    # pipx install conan
    # LLVM path is broken for clang-scan-deps, use the command below
    # export PATH=/usr/lib/llvm-18/bin:$PATH
    export PATH=/usr/lib/llvm-21/bin:$PATH
}

setup_env_windows(){
    if [ "$OSTYPE" != "msys" ]; then
        return
    fi
    local packages=(
        "Kitware.CMake"
        #clang
        "LLVM.LLVM"
        "Ninja-build.Ninja"
        # JFrog.Conan
        # For audio creation
        # Csound.Csound # Need csoundqt too
        # supercollider # Try supercollider too
    )
    for pkg in "${packages[@]}"; do
        pkg_name="${pkg%% *}"
        if ! winget list --id=$pkg_name --exact >/dev/null 2>&1; then
            echo "Installing $pkg..."
            winget install --id=$pkg --exact --silent --accept-package-agreements --accept-source-agreements
        else
            echo "$pkg already installed"
        fi
    done
    # Reload paths to use the new installs in the same session
    # export PATH="$(cmd.exe /c echo %PATH% 2>/dev/null | tr -d '\r')"
    export PATH="$PATH:/c/Program Files/LLVM/bin"
    # export PATH="$PATH:/c/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.50.35717/bin/Hostx64/x64"
}

setup_conan(){
    # conan profile path default >/dev/null 2>&1 || conan profile detect
    conan install $SCRIPTDIR \
        -v \
        -s compiler.cppstd=17 \
        -pr:h=$SCRIPTDIR/conan_windows_host.txt \
        -pr:b=$SCRIPTDIR/conan_windows_build.txt \
        --output-folder=build/conan \
        --build=never \
        || exit $?
}

setup_vcpkg(){
    local COMMON_SETTINGS=(
        --x-manifest-root=$SCRIPTDIR \
        --debug
    )

    cd $SCRIPTDIR
    echo "Installing Vcpkg..."
    mkdir ./vcpkg
    cd ./vcpkg
    git clone "https://github.com/microsoft/vcpkg" .
    git fetch
    git checkout "2026.06.24"
    $SCRIPTDIR/vcpkg/bootstrap-vcpkg.sh
    $SCRIPTDIR/vcpkg/vcpkg install "${COMMON_SETTINGS[@]}" || exit $?
    $SCRIPTDIR/vcpkg/vcpkg list
    cd $SCRIPTDIR
}

# External tools are for resource generation only, not included in building source code
download_external_tools(){
    mkdir -p $SCRIPTDIR/build/external/
    cd $SCRIPTDIR/build/external/
    # Default is linux
    local URL_DXC="https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.8.2505.1/linux_dxc_2025_07_14.x86_64.tar.gz"
    if [[ "$OSTYPE" == "msys" ]]; then
        URL_DXC="https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.8.2505.1/dxc_2025_07_14.zip"
    fi

    download_extract "$SCRIPTDIR/build/external/dxc" $URL_DXC
}

build_chuck(){
    if [[ "$OSTYPE" == "linux-gnu" ]]; then
        local URL_CHUCK="https://github.com/ccrma/chuck/archive/refs/heads/main.zip"
        download_extract "$SCRIPTDIR/build/external/chuck" $URL_CHUCK
        (cd "$SCRIPTDIR/build/external/chuck/chuck-main/src" && make linux-all) || exit $?
    fi
}

download(){
    local LOCAL_FILE_DIR="$1"
    local URL="$2"

    if [ ! -f $LOCAL_FILE_DIR ]; then
        echo "File ($LOCAL_FILE_DIR) not found. Downloading from ($URL)"
        (mkdir -p $(dirname $LOCAL_FILE_DIR)) || exit $?
        (curl -L $URL -o $LOCAL_FILE_DIR) || exit $?
    else
        echo "File ($LOCAL_FILE_DIR) already exists. Skipping."
    fi
    (chmod +x $LOCAL_FILE_DIR) || exit $?
}

download_extract(){
    local EXTRACT_DIR="$1"
    local URL="$2"
    local COMPRESSED="./download.tmp"

    rm -rf $COMPRESSED
    if [ ! -d $EXTRACT_DIR ]; then
        echo "Directory ($EXTRACT_DIR) not found. Downloading from ($URL)"
        (mkdir -p $EXTRACT_DIR) || exit $?
        (curl -L $URL -o $COMPRESSED) || exit $?
        echo "Extracting to ($EXTRACT_DIR)"
        (tar -xf $COMPRESSED -C $EXTRACT_DIR) ||
        (unzip $COMPRESSED -d $EXTRACT_DIR) ||
        exit $?
    else
        echo "Directory ($EXTRACT_DIR) already exists. Skipping."
    fi
    rm -rf $COMPRESSED
}

build(){
    if [ "$BUILD" = "false" ]; then
        return
    fi
    local CMAKE_CONFIG="$1"
    local CMAKE_DIR="$2"
    local BUILD_DIR="$3"
    local C_COMPILER="clang"
    local CXX_COMPILER="clang++"
    if [ "$OSTYPE" = "msys" ]; then
        C_COMPILER="clang-cl"
        CXX_COMPILER="clang-cl"
    fi
    echo "Building $CMAKE_CONFIG at $CMAKE_DIR ..."

    mkdir -p $CMAKE_DIR/$BUILD_DIR/$CMAKE_CONFIG
    cd $CMAKE_DIR/$BUILD_DIR/$CMAKE_CONFIG
    local COMMON_SETTINGS=(
        -S ../..
        -B .
        -DCMAKE_BUILD_TYPE="$CMAKE_CONFIG"
        -DCMAKE_C_COMPILER="$C_COMPILER"
        -DCMAKE_CXX_COMPILER="$CXX_COMPILER"
        # -DCMAKE_CXX_COMPILER_CLANG_SCAN_DEPS=/usr/bin/clang-scan-deps-21
        # -DCMAKE_CXX_FLAGS="-stdlib=libc++"
        # The extra flags beside libc++ is for linking clang libraries statically, these libs are not native on linux systems
        # -DCMAKE_EXE_LINKER_FLAGS="-stdlib=libc++ -static-libstdc++ -static-libgcc"
        # -----------------------
        # Link statically against even standard libs
        # -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc"
        # -DCMAKE_EXE_LINKER_FLAGS="-static -static-libstdc++ -static-libgcc"
        # -----------------------
        # -DCMAKE_TOOLCHAIN_FILE=$CMAKE_DIR/$BUILD_DIR/conan/conan_toolchain.cmake
        -DCMAKE_TOOLCHAIN_FILE=$SCRIPTDIR/vcpkg/scripts/buildsystems/vcpkg.cmake
        -G Ninja
    )
    if [ "$LOG_LEVEL" = "VERBOSE" ]; then
        COMMON_SETTINGS+=(
            --log-level=$LOG_LEVEL
            --trace-expand
            --fresh
            --trace-source=Clang-CXX-CXXImportStd.cmake
        )
    fi
    cmake "${COMMON_SETTINGS[@]}" || exit $?
    cmake --build ./ --parallel ${JOBS} || exit $?

    echo "Finished building $CMAKE_CONFIG at $CMAKE_DIR"
}

compile_shaders(){
    echo "Compiling shaders ..."
    local VCPKG_OS="x64-windows"
    if [ "$OSTYPE" = "linux-gnu" ]; then
        VCPKG_OS="x64-linux"
    fi
    local SHADER_SLANG_DIR="$SCRIPTDIR/vcpkg_installed/$VCPKG_OS/tools/shader-slang"
    local SHADER_SLANG_EXE="$SHADER_SLANG_DIR/slangc"
    local SHADER_COMPILE_DIR="$SCRIPTDIR/resources/shaders_compiled/"
    mkdir -p $SHADER_COMPILE_DIR
    for file in $SCRIPTDIR/shaders/*.slang; do
        if [ -f "$file" ]; then
            local FILENAME=$((basename "$file") || exit $?)
            local OUT_FILE="$SHADER_COMPILE_DIR/$FILENAME.spv"
            ($SHADER_SLANG_EXE \
                "$file" -I $SCRIPTDIR/shaders/include \
                -target spirv -profile spirv_1_0 \
                -o $OUT_FILE) || exit $? # only support vulkan for now
            if [ ! -s "$OUT_FILE" ]; then
                echo "Error: Output file $OUT_FILE was not generated!" >&2
                exit 1
            fi
        fi
    done
    echo "Finished compiling shaders ..."
}

compile_csound(){
    if [ "$OSTYPE" != "linux-gnu" ]; then
        return
    fi
    echo "Compiling csound ..."
    local AUDIO_DIR="$SCRIPTDIR/resources/audio"
    mkdir -p $AUDIO_DIR
    csound -o $AUDIO_DIR/example.wav $SCRIPTDIR/audio/csound/example.csd
    echo "Finished compiling csound ..."
}

copy_resources(){
    mkdir -p $SCRIPTDIR/build/$CMAKE_CONFIG/bin/
    mkdir -p $SCRIPTDIR/build/$CMAKE_CONFIG/bin/resources/font
    local TARGET_NOTO_REGULAR="$SCRIPTDIR/build/$CMAKE_CONFIG/bin/resources/font/NotoSans-Regular.ttf"
    (cp -rf $SCRIPTDIR/resources $SCRIPTDIR/build/$CMAKE_CONFIG/bin/) || exit $?
    [ ! -f $TARGET_NOTO_REGULAR ] && ((curl -L $URL_NOTO_REGULAR -o $TARGET_NOTO_REGULAR) || exit $?)
    # Sync the resources at test binary folder
    # (cp -rf $SCRIPTDIR/build/$CMAKE_CONFIG/bin/resources/ $SCRIPTDIR/build/$CMAKE_CONFIG/bin_test/resources/) || exit $?
    # (cp -rf $SCRIPTDIR/winpos.sh $SCRIPTDIR/build/$CMAKE_CONFIG/bin_test/) || exit $?
}

update_package_struct(){
    if [ "$UPDATE_PACKAGE" = "false" ]; then
        return
    fi
        if [ "$OSTYPE" != "linux-gnu" ]; then
        return
    fi
    local PACKAGE_DIR="$SCRIPTDIR/build/$CMAKE_CONFIG/bin"
    local PACKAGE_STRUCTURE="$SCRIPTDIR/package_structure.$OSTYPE.$CMAKE_CONFIG.txt"
    echo "Updating package struct ..."
    mkdir $(dirname $PACKAGE_STRUCTURE)
    tree -F $PACKAGE_DIR > $PACKAGE_STRUCTURE
}

validate_package_struct(){
    if [ "$OSTYPE" != "linux-gnu" ]; then
        return
    fi
    local PACKAGE_DIR="$SCRIPTDIR/build/$CMAKE_CONFIG/bin"
    local PACKAGE_STRUCTURE="$SCRIPTDIR/package_structure.$OSTYPE.$CMAKE_CONFIG.txt"
    echo "Validating package struct ..."
    (diff <(tree -F $PACKAGE_DIR) $PACKAGE_STRUCTURE) || exit $?
}

run(){
    if [ "$RUN" = "false" ]; then
        return
    fi
    echo "Running binary ..."
    $SCRIPTDIR/build/$CMAKE_CONFIG/bin/game_alpha.Linux.$CMAKE_CONFIG.x86_64 ||
    $SCRIPTDIR/build/$CMAKE_CONFIG/bin/game_alpha.Windows.$CMAKE_CONFIG.AMD64.exe ||
    exit $?
}

test(){
    if [ "$RUN" != "false" ]; then
        return
    fi
    if [ "$TEST" = "false" ]; then
        return
    fi
    echo "Running test ..."
    $SCRIPTDIR/build/$CMAKE_CONFIG/bin_test/test_alpha.Linux.$CMAKE_CONFIG.x86_64 ||
    $SCRIPTDIR/build/$CMAKE_CONFIG/bin_test/test_alpha.Windows.$CMAKE_CONFIG.AMD64.exe ||
    exit $?
}

main "$@"