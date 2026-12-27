#!/usr/bin/env bash
set -e

CXX_BIN="${CXX:-clang++}"
if ! command -v "$CXX_BIN" >/dev/null 2>&1; then
    CXX_BIN="g++"
fi
rm -rf ./build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$CXX_BIN"
cmake --build build -j"$(nproc)"
strip -s build/mp32qr
echo "Done with: ./build/mp32qr"

read -r -p "Install mp32qr to /usr/bin? [y/N]: " ans
case "${ans,,}" in
    y|yes|д|да)
        sudo cmake --install build
        echo "Installed to: /usr/bin/mp32qr"
        ;;
    *)
        echo "Skipped system installation."
        ;;
esac
