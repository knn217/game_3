#!/usr/bin/env bash
set -e

BIN="$1"

if [ -z "$BIN" ]; then
    echo "Usage: $0 <binary>"
    exit 1
fi

if [ ! -f "$BIN" ]; then
    echo "Binary not found: $BIN"
    exit 1
fi

declare -A libs

# collect libs
while read -r line; do
    path=$(echo "$line" | awk '{print $3}')
    if [ -f "$path" ]; then
        real=$(readlink -f "$path")
        libs["$real"]=1
    fi
done < <(ldd "$BIN")

convert_to_closest_unit() {
    numfmt --to=iec --suffix=B "$1"
}

bin_size=$(stat -c %s "$BIN")

echo "Binary: $BIN"
echo "Binary size: $(convert_to_closest_unit "$bin_size")"
echo

total=$bin_size

echo "Libraries:"

for lib in $(printf "%s\n" "${!libs[@]}" | sort); do
    size=$(stat -c %s "$lib")
    printf "%-60s %10s\n" "$lib" "$(convert_to_closest_unit "$size")"
    total=$((total + size))
done

echo
echo "Total size (binary + libs): $(convert_to_closest_unit "$total")"