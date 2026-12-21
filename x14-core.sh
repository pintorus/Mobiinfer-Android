#!/bin/bash
set -eu
cd "$(dirname "$0")"
lib=Android-App/MobiInfer-Android/app/src/main/jniLibs/arm64-v8a
bin=$ANDROID_HOME/ndk/27.0.12077973/toolchains/llvm/prebuilt/linux-x86_64/bin
obj=build-x14-core
mkdir -p "$obj"
export obj bin
compile_core(){
 out=$obj/${1//\//_}.o
 if [[ ! -f $out || $1 -nt $out || ( $1 == src/llama-moe-slot* && ( src/x14-experts.h -nt $out || src/llama-moe-slot-impl.h -nt $out ) ) ]]; then
 "$bin"/aarch64-linux-android24-clang++ -std=c++17 -O2 -fPIC -ffunction-sections -fdata-sections -Isrc -Iinclude -Iggml/include -Iggml/src -Ivendor -DLLAMA_SHARED -DLLAMA_BUILD -DGGML_USE_CPU -c "$1" -o "$out"
 fi
}
export -f compile_core
{ awk '/^ +[^ ]+\.cpp$/ {print "src/"$1}' src/CMakeLists.txt; printf '%s\n' src/models/*.cpp; } | xargs -P 9 -n1 bash -ec 'compile_core "$1"' _
"$bin"/aarch64-linux-android24-clang++ -shared -static-libstdc++ -Wl,--gc-sections,-z,defs,-z,max-page-size=16384,-soname,libllama.so "$obj"/*.o -L"$lib" -llog -lggml -lggml-cpu -lggml-vulkan -lggml-hexagon -lggml-base -o "$obj"/libllama.so
"$bin"/llvm-strip -o "$lib"/libllama.so "$obj"/libllama.so
