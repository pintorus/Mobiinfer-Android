#!/bin/bash
set -eu
cd "$(dirname "$0")"
app=Android-App/MobiInfer-Android/app/src/main
lib=$app/jniLibs/arm64-v8a
bin=$ANDROID_HOME/ndk/27.0.12077973/toolchains/llvm/prebuilt/linux-x86_64/bin
obj=build-x14-native
mkdir -p "$obj"
export obj bin
compile_one(){
  out=$obj/$(basename "$1").o
  if [[ ! -f $out || $1 -nt $out || ( $1 == tools/server/server-context.cpp && tools/server/x14-split.h -nt $out ) ]]; then
    "$bin"/aarch64-linux-android24-clang++ -DLLAMA_HTTP_NO_UI -std=c++17 -O2 -fPIC -ffunction-sections -fdata-sections -I. -Icommon -Iinclude -Iggml/include -Iggml/src -Itools/mtmd -Itools/omni -Itools/omni/voxcpm2 -Ivendor -Ivendor/cpp-httplib -Itools/server -DGGML_SYSTEM_ARCH=ARM -DGGML_CPU_KLEIDIAI=1 -DGGML_OPENMP=1 -c "$1" -o "$out"
  fi
}
export -f compile_one
printf '%s\n' "$app"/cpp/{llama_jni,moe_runtime,moe_kvsnap,omni_jni}.cpp tools/server/{server-chat,server-task,server-queue,server-common,server-context,server-http,q4-rs-probe}.cpp tools/omni/voxcpm2/voxcpm2_{llm,fsq,transformer,localenc,locdit,cfm,components,audiovae,runtime}.cpp vendor/cpp-httplib/httplib_stub.cpp | xargs -P 8 -n1 bash -ec 'compile_one "$1"' _
"$bin"/aarch64-linux-android24-clang++ -shared -static-libstdc++ -Wl,--gc-sections,-z,defs,-z,max-page-size=16384,-soname,libmobiinfer.so "$obj"/*.o -L"$lib" -lmtmd -landroid -llog -lomni -lllama-common -lllama -lggml -lggml-cpu -lggml-vulkan -lggml-hexagon -lggml-base -o "$obj"/libmobiinfer.so
"$bin"/llvm-strip -o "$lib"/libmobiinfer.so "$obj"/libmobiinfer.so
