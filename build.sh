set -e

PRESET="debug-ninja"
OUT="out/build/${PRESET}"
EXENAME="veinbash"
DELETECACHE=0
CONFIGURE=0
BUILD=0
RUN=0

usage() {
    cat <<EOF
Usage:
    $0 -o  | --out
    $0 -dc | --deletecache
    $0 -c  | --configure
    $0 -b  | --build
    $0 -r  | --run
    $0 br
    $0 cbr
    $0 -h| --help | help
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        -h|--help|help)
            usage
            exit 0
            ;;
        -o|--out)
            if [ -n "$2" ]; then
                OUT="$2"
                shift
            else
                echo "Error: $1 requires a directory argument" >&2
                exit 1
            fi
            ;;
        -dc|--deletecache)
            DELETECACHE=1
            ;;
        -c|--configure)
            CONFIGURE=1
            ;;
        -b|--build)
            BUILD=1
            ;;
        -r|--run)
            RUN=1
            ;;
        br)
            BUILD=1
            RUN=1
            ;;
        cbr)
            CONFIGURE=1
            BUILD=1
            RUN=1
            ;;
        *)
            echo "Unknown command: $1" >&2
            usage >&2
            exit 1
            ;;
    esac
    shift
done


if [ "$DELETECACHE" -eq 1 ]; then
    rm -f "${OUT}/CMakeCache.txt"
fi

if [ "$CONFIGURE" -eq 1 ]; then
    cmake -S . -B "$OUT" --preset "$PRESET"
fi

if [ "$BUILD" -eq 1 ]; then
    cmake --build "$OUT"
fi

if [ "$RUN" -eq 1 ]; then
    "./${OUT}/${EXENAME}"
fi