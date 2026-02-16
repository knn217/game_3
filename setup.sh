#!/bin/bash

SCRIPTDIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )

CMAKE_CONFIG=Debug
BUILD=false
RUN=false
JOBS=1

SHORT_OPTS=\
c:\
b\
r\
a\
j:
LONG_OPTS=\
config:,\
build,\
run,\
all,\
jobs:

URL_NOTO_REGULAR="https://github.com/notofonts/noto-fonts/raw/main/hinted/ttf/NotoSans/NotoSans-Regular.ttf"

main(){
    parse "$@"
    set_config
    choices
    build $CMAKE_CONFIG $SCRIPTDIR build
    copy_resources
    run
    choices
}

parse(){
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
            -c | --config ) CMAKE_CONFIG="$2"; shift 2 ;;
            -b | --build )  BUILD=true; shift ;;
            -r | --run )    RUN=true; shift ;;
            -a | --all )    ENGINE=true; BUILD=true; RUN=true; shift ;;
            -j | --jobs )   JOBS="$2"; shift 2 ;;
            -- ) shift; break ;;
            * ) break ;;
        esac
    done
}

choices(){
    echo "================="
    echo "OS:               $OSTYPE"
    echo "CMAKE_CONFIG:     $CMAKE_CONFIG"
    echo "BUILD:            $BUILD"
    echo "RUN:              $RUN"
    echo "JOBS:             $JOBS"
    echo "================="
}

build(){
    if [ "$BUILD" = "false" ]; then
        return
    fi
    local CMAKE_CONFIG="$1"
    local CMAKE_DIR="$2"
    local BUILD_DIR="$3"
    echo "Building $CMAKE_CONFIG at $CMAKE_DIR ..."

    mkdir -p $CMAKE_DIR/$BUILD_DIR/$CMAKE_CONFIG
    cd $CMAKE_DIR/$BUILD_DIR/$CMAKE_CONFIG
    local COMMON_SETTINGS=(
        -S ../..
        -B .
        -DCMAKE_BUILD_TYPE=$CMAKE_CONFIG
        -DCMAKE_C_COMPILER=clang 
        -DCMAKE_CXX_COMPILER=clang++
        -DCMAKE_CXX_FLAGS="-stdlib=libc++"
        # The extra flags beside libc++ is for linking clang libraries statically, these libs are not native on linux systems
        -DCMAKE_EXE_LINKER_FLAGS="-stdlib=libc++ -static-libstdc++ -static-libgcc"
        -G Ninja
        # --log-level=VERBOSE
        # --trace-expand
    )
    cmake "${COMMON_SETTINGS[@]}" || exit $?
    cmake --build ./ --parallel ${JOBS} || exit $?

    echo "Finished building $CMAKE_CONFIG at $CMAKE_DIR"
}

copy_resources(){
    mkdir -p $SCRIPTDIR/build/$CMAKE_CONFIG/bin/
    mkdir -p $SCRIPTDIR/build/$CMAKE_CONFIG/bin/resources/font
    local TARGET_NOTO_REGULAR="$SCRIPTDIR/build/$CMAKE_CONFIG/bin/resources/font/NotoSans-Regular.ttf"
    (cp -rf $SCRIPTDIR/resources $SCRIPTDIR/build/$CMAKE_CONFIG/bin/) || exit $?
    [ ! -f $TARGET_NOTO_REGULAR ] && ((curl -L $URL_NOTO_REGULAR -o $TARGET_NOTO_REGULAR) || exit $?)
}

run(){
    if [ "$RUN" = "false" ]; then
        return
    fi
    $SCRIPTDIR/build/$CMAKE_CONFIG/bin/gdgame.Linux.$CMAKE_CONFIG.x86_64 ||
    $SCRIPTDIR/build/$CMAKE_CONFIG/bin/gdgame.Windows.$CMAKE_CONFIG.AMD64.exe ||
    exit $?
}

main "$@"