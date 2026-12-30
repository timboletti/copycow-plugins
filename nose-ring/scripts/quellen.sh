# Gemeinsame Liste fuer build_mac.sh und build_linux.sh
RINGS="dsp/rings/dsp/part.cc dsp/rings/dsp/fm_voice.cc dsp/rings/dsp/resonator.cc dsp/rings/dsp/string.cc dsp/rings/resources.cc dsp/stmlib/dsp/units.cc dsp/stmlib/utils/random.cc"
QUELLEN="src/plugin.cpp src/editor.cpp src/engine.cpp src/native_view.cpp src/presets.cpp $RINGS"
AUQUELLEN="src/au.cpp ${QUELLEN#* }"   # die AU-Huelle nimmt plugin.cpp selbst mit
FLAGS="-std=c++17 -O3 -DNDEBUG -DRELEASE=1 -DTEST -fvisibility=hidden -fvisibility-inlines-hidden -fno-math-errno -fno-sanitize=undefined -Wno-c23-extensions -Wno-pragma-pack -Idsp -Isrc -shared -fPIC -s"
WINFLAGS="-target x86_64-windows-gnu -std=c++17 -O3 -DNDEBUG -DRELEASE=1 -DTEST -D_USE_MATH_DEFINES -fno-math-errno -fno-sanitize=undefined -Wno-c23-extensions -Wno-pragma-pack -Idsp -Isrc"
TESTFLAGS="-std=c++17 -O2 -DTEST -DRELEASE=1 -fno-sanitize=undefined -Wno-c23-extensions -Wno-pragma-pack -Idsp -Isrc"
VERSION=$(sed -n 's/.*NR_VERSION "\(.*\)".*/\1/p' src/version.h)
