SCRIPTDIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
CHUCK_DIR=$SCRIPTDIR/../../build/external/chuck/chuck-main/src/chuck

$CHUCK_DIR "$@"