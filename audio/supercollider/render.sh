#!/bin/bash

# Usage: scrender input.scd output.wav
INPUT_FILE=""
OUTPUT_FILE=""
TEST_AUDIO=false

main(){
    parse "$@"
    choices
    compile_super_collider
    test_audio
    choices
}

parse(){
    local SHORT_OPTS="
    i:
    o:
    t
    "
    local LONG_OPTS="
    input:,
    output:,
    test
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
            -i | --input )  INPUT_FILE="$2"; shift 2 ;;
            -o | --output ) OUTPUT_FILE="$2"; shift 2 ;;
            -t | --test )    TEST_AUDIO=true; shift ;;
            -- ) shift; break ;;
            * ) break ;;
        esac
    done
}

choices(){
    echo "================="
    echo "OS:               $OSTYPE"
    echo "INPUT_FILE:       $INPUT_FILE"
    echo "OUTPUT_FILE:      $OUTPUT_FILE"
    echo "TEST_AUDIO:       $TEST_AUDIO"
    echo "================="
}

compile_super_collider(){
    # Run sclang and pass the output path as a global variable
    if [ ! -f $INPUT_FILE ]; then
        echo "Input file ($INPUT_FILE) not found"
        exit 1
    fi
    if [ -z $OUTPUT_FILE ]; then
        echo "Output file is empty"
        exit 1
    fi
    (mkdir -p $(dirname $OUTPUT_FILE)) || exit $?
    OUTPATH=$OUTPUT_FILE sclang $INPUT_FILE
}

test_audio(){
    if [ "$TEST_AUDIO" = "false" ]; then
        return
    fi
    aplay $OUTPUT_FILE
}

main "$@"