#!/usr/bin/env bash
# mayhem/build.sh — builds HPCC jlib twice (sanitized + coverage-instrumented for the fuzzers, plain for
# the self-test) and links every harness in mayhem/harnesses/ as a libFuzzer binary and a standalone
# reproducer. Upstream's CMake build requires the vcpkg tree; this compiles the same jlib source list
# (mayhem/jlib.mk) against Debian -dev packages and the jwt-cpp headers under /opt/toolchains/deps.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export CC CXX

cd "$SRC"
OUT="$SRC/mayhem/out"
mkdir -p "$OUT"

# jlib's dependencies, as upstream links them (system/jlib/CMakeLists.txt), from the distro.
LIBS="-llz4 -lyaml -lcurl -lzstd -lssl -lcrypto -lz -luring -lprotobuf
      -lopentelemetry_exporter_ostream_span -lopentelemetry_exporter_in_memory
      -lopentelemetry_exporter_otlp_http -lopentelemetry_exporter_otlp_http_client
      -lopentelemetry_otlp_recordable -lopentelemetry_http_client_curl -lopentelemetry_proto
      -lopentelemetry_trace -lopentelemetry_resources -lopentelemetry_logs -lopentelemetry_metrics
      -lopentelemetry_common -lopentelemetry_version -ldl -lpthread -lrt"

# UBSan's alignment check is relaxed (only that check): jlib reads packed on-disk headers through
# casts on purpose (e.g. jstream.cpp's block header, "Technically illegal - should copy to an aligned
# object"), so every valid event/compressed stream trips it. Upstream's own sanitizer build does the
# same (cmake_modules/commonSetup.cmake: -fno-sanitize=alignment). ASan and the rest of UBSan halt.
[ -n "$SANITIZER_FLAGS" ] && SANITIZER_FLAGS="$SANITIZER_FLAGS -fno-sanitize=alignment"

# 1) Fuzz build of jlib: project code gets the sanitizers, DWARF-3 and libFuzzer coverage.
FUZZ_FLAGS="-O1 $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link"
make -f mayhem/jlib.mk -j"$MAYHEM_JOBS" OBJDIR=mayhem/build-fuzz FLAGS="$FUZZ_FLAGS" mayhem/build-fuzz/libjlib.a

# 2) Harnesses: libFuzzer binary + standalone reproducer each. lsan_off.cc disables leak checking.
HINC="-Imayhem/include -Isystem/jlib -Isystem/include -D_LINUX -D_REENTRANT -D_GNU_SOURCE -D_FILE_OFFSET_BITS=64"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o mayhem/build-fuzz/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o mayhem/build-fuzz/standalone_main.o
JLIB_A="-Wl,--whole-archive mayhem/build-fuzz/libjlib.a -Wl,--no-whole-archive"
for h in mayhem/harnesses/fuzz_*.cpp; do
  n=$(basename "$h" .cpp)
  $CXX -std=c++17 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS $HINC -c "$h" -o "mayhem/build-fuzz/$n.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "mayhem/build-fuzz/$n.o" mayhem/build-fuzz/lsan_off.o \
      $JLIB_A $LIBS -o "$OUT/$n"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "mayhem/build-fuzz/$n.o" mayhem/build-fuzz/standalone_main.o \
      mayhem/build-fuzz/lsan_off.o $JLIB_A $LIBS -o "$OUT/$n-standalone"
done

# 3) Self-test (the functional oracle run by mayhem/test.sh): plain jlib build, normal flags.
make -f mayhem/jlib.mk -j"$MAYHEM_JOBS" OBJDIR=mayhem/build-test FLAGS="-O1 -g $COVERAGE_FLAGS" mayhem/build-test/libjlib.a
$CXX -std=c++17 -O1 -g $COVERAGE_FLAGS $HINC mayhem/selftest/jlib_selftest.cpp \
    -Wl,--whole-archive mayhem/build-test/libjlib.a -Wl,--no-whole-archive $LIBS -o "$OUT/jlib_selftest"
echo "build.sh: done"
