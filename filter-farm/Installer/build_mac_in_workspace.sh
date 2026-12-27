#!/bin/bash
# Builds the Mac plugin (VST3 + AU, arm64 + x86_64) in the Linux workspace on a Mac, with Apple's SDK from that Mac.
# Needs /tmp/ff/env (conda-forge: clangxx=19 clang=19 lld=19 llvm-tools=19), cmake and ninja (pip), the source in /tmp/ff/src/FILTER-FARM.
# A call may last 180 s at most there, so run the steps one by one: setup, config, make, pack
set -u; F=/tmp/ff; E=$F/env/bin; N="CC FILTER-FARM"; export PATH=$HOME/.local/bin:$PATH; cd $F
SDK="${SDK:-$HOME/mnt/SDKs/MacOSX15.5.sdk}"
case "$1" in
setup)
  mkdir -p sdk rt
  tar cf - -C "$SDK" --exclude=PrivateFrameworks --exclude='*.swiftinterface' --exclude='*.swiftmodule' --exclude='*.swiftcrossimport' --exclude=usr/share usr System/Library/Frameworks System/Cryptexes SDKSettings.json SDKSettings.plist 2>/dev/null | tar xf - -C sdk
  chmod -R u+w sdk; find sdk -newermt now -exec touch -h {} +
  [ -d juce ] || git clone -q --depth 1 -b 8.0.15 https://github.com/juce-framework/JUCE.git juce
  for f in os_version_check.c divdc3.c divsc3.c muldc3.c mulsc3.c powidf2.c powisf2.c int_lib.h int_types.h int_endianness.h int_math.h int_util.h fp_lib.h fp_mode.h; do curl -sSL -o rt/$f https://raw.githubusercontent.com/llvm/llvm-project/llvmorg-19.1.7/compiler-rt/lib/builtins/$f; done
  [ -x rcodesign ] || { curl -sSL "https://github.com/indygreg/apple-platform-rs/releases/download/apple-codesign%2F0.29.0/apple-codesign-0.29.0-aarch64-unknown-linux-musl.tar.gz" | tar xz; mv apple-codesign*/rcodesign .; }
  # headers for JUCE's own build helper, which runs on Linux
  [ -d x11 ] || { MAMBA_ROOT_PREFIX=$F/mamba ./micromamba create -y -q -p $F/x11 -c conda-forge xorg-libxrandr xorg-libxinerama xorg-libxcursor xorg-libxcomposite xorg-xorgproto >/dev/null; rm -rf mamba; }
  ln -sf $E/llvm-lipo $E/lipo
  for a in arm64 x86_64; do
    mkdir -p rt/$a; for f in rt/*.c; do $E/clang -target $a-apple-macos11.0 -isysroot sdk -O2 -c $f -o rt/$a/$(basename $f .c).o; done; $E/llvm-ar rcs rt/lib_$a.a rt/$a/*.o
    { echo "set(CMAKE_SYSTEM_NAME Darwin)"; echo "set(CMAKE_SYSTEM_VERSION 20.0)"; echo "set(CMAKE_SYSTEM_PROCESSOR $a)"
      echo "set(CMAKE_OSX_SYSROOT $F/sdk CACHE PATH \"\")"; echo "set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING \"\")"
      for l in C CXX OBJC OBJCXX; do case $l in *CXX) c=clang++;; *) c=clang;; esac; echo "set(CMAKE_${l}_COMPILER $E/$c)"; echo "set(CMAKE_${l}_COMPILER_TARGET $a-apple-macos11.0)"; done
      echo "set(CMAKE_AR $E/llvm-ar CACHE FILEPATH \"\")"; echo "set(CMAKE_RANLIB $E/llvm-ranlib CACHE FILEPATH \"\")"; echo "set(CMAKE_INSTALL_NAME_TOOL $E/llvm-install-name-tool CACHE FILEPATH \"\")"
      for k in EXE SHARED MODULE; do echo "set(CMAKE_${k}_LINKER_FLAGS_INIT -fuse-ld=lld)"; done
      echo "set(CMAKE_CXX_STANDARD_LIBRARIES $F/rt/lib_$a.a)"; echo "set(CMAKE_FIND_ROOT_PATH $F/sdk)"; echo "set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)"; } > tc_$a.cmake
  done;;
config)
  a=$2; CPLUS_INCLUDE_PATH=$F/x11/include C_INCLUDE_PATH=$F/x11/include cmake -G Ninja -S src/FILTER-FARM -B b_$a -DCMAKE_TOOLCHAIN_FILE=$F/tc_$a.cmake -DCMAKE_OSX_ARCHITECTURES=$a -DJUCE_PATH=$F/juce -DCMAKE_BUILD_TYPE=Release -DFS_VST3_MANIFEST=OFF > cfg_$a.log 2>&1; echo "config $a: $?";;
make)
  timeout 165 ninja -C b_$2 FilterFarm_VST3 FilterFarm_AU 2>&1 | grep -E "error|FAILED" | cut -c1-300; ninja -C b_$2 -n FilterFarm_VST3 FilterFarm_AU | tail -1;;
pack)
  rm -rf dist; mkdir dist
  for t in VST3:vst3 AU:component; do k=${t%%:*}; x=${t##*:}; cp -r "b_arm64/FilterFarm_artefacts/Release/$k/$N.$x" dist/
    $E/llvm-lipo -create b_{arm64,x86_64}/FilterFarm_artefacts/Release/$k/"$N.$x/Contents/MacOS/$N" -output "dist/$N.$x/Contents/MacOS/$N"; $E/llvm-strip -x "dist/$N.$x/Contents/MacOS/$N"; chmod 755 "dist/$N.$x/Contents/MacOS/$N"
    [ $x = vst3 ] && { mkdir -p "dist/$N.vst3/Contents/Resources"; cp src/FILTER-FARM/Installer/moduleinfo.json "dist/$N.vst3/Contents/Resources/"; }
    ./rcodesign sign "dist/$N.$x" 2>&1 | tail -1; file "dist/$N.$x/Contents/MacOS/$N" | cut -c1-140; done;;
esac
