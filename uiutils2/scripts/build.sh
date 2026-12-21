#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler=default
mode=Release
shared=OFF
platform="$(uname -s)"
args=()
jobs="${CMAKE_BUILD_PARALLEL_LEVEL:-3}"
test=ON
output=""
prefix=""
while (($#)); do
    case "$1" in
      --compiler) compiler="${2:?use clang, gcc or default}"; shift 2 ;;
      --shared) shared=ON; shift ;;
      --debug) mode=Debug; shift ;;
      --no-test) test=OFF; shift ;;
      --build-dir) output="${2:?missing build directory}"; shift 2 ;;
      --install) prefix="${2:?missing install directory}"; shift 2 ;;
      --jobs) jobs="${2:?missing job count}"; shift 2 ;;
      --help|-h)
        echo "build.sh [--compiler clang|gcc|default] [--shared] [--debug] [--install PATH] [--build-dir PATH] [--jobs N] [--no-test] [-- CMake options]"; exit 0 ;;
      --) shift;args+=("$@");break ;;
      -D*|-C*) args+=("$1");shift ;;
      *) echo "Unknown option: $1" >&2;exit 2 ;;
    esac
done
case "$compiler" in
    default) ;;
    clang) export CC="${ST_CC:-clang}" CXX="${ST_CXX:-clang++}" ;;
    gcc) export CC="${ST_CC:-gcc}" CXX="${ST_CXX:-g++}" ;;
    *) echo "Choose clang, gcc or default" >&2;exit 2 ;;
esac
kind=static
[[ "$shared" == OFF ]] || kind=shared
out="${output:-$root/build/$platform-$compiler-$kind-$mode}"
cmake -S "$root" -B "$out" -G Ninja "-DCMAKE_BUILD_TYPE=$mode" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    "-Dsimpleutils_BUILD_SHARED=$shared" "-DBUILD_TESTING=$test" "${args[@]}"
cmake --build "$out" --config "$mode" --parallel "$jobs"
if [[ "$test" == ON ]]; then
    ctest --test-dir "$out" -C "$mode" --output-on-failure --no-tests=error
fi
if [[ -n "$prefix" ]]; then cmake --install "$out" --config "$mode" --prefix "$prefix"; fi
echo "Build: $out"
