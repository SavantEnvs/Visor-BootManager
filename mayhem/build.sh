#!/usr/bin/env bash
# Host-builds Visor's untrusted-input parsers (image/animation decoders, boot.conf + theme parser)
# against gnu-efi headers and a small firmware shim, as libFuzzer harnesses + standalone reproducers,
# plus a plain (unsanitized) selftest that mayhem/test.sh runs.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
cd "$SRC"

# CHAR16 is 16 bits: string literals must be too (-fshort-wchar), as in the real EFI build.
INC="-I$SRC/src/include -I/usr/include/efi -I/usr/include/efi/x86_64"
COMMON="-DGNU_EFI_USE_MS_ABI -fshort-wchar -O1 -w $INC"
S=src
DEC="$S/decoders/png_decoder.c $S/decoders/gif_decoder.c $S/decoders/anim.c $S/decoders/mjpeg_decoder.c $S/decoders/mp4_decoder.c $S/decoders/vbg_decoder.c"
CFG="$S/config/config.c $S/config/config_keys.c $S/config/config_entry.c $S/config/config_util.c $S/config/config_luks.c $S/config/config_snapshots.c $S/config/config_recovery.c $S/gui/accent.c"

mkdir -p mayhem/build/fuzz mayhem/build/test

obj() { # obj <outdir> <flags> <src> [extra cc flags]
  local out="$1" flags="$2" f="$3"; shift 3
  local o="$out/$(echo "$f" | tr '/' '_').o"
  $CC $flags $COMMON "$@" -c "$f" -o "$o"
  echo "$o"
}

# ---- fuzz build (sanitized, DWARF 3) -------------------------------------------------------------
FF="$SANITIZER_FLAGS $DEBUG_FLAGS"
# SanCov edge instrumentation of the project objects, so libFuzzer sees coverage inside the parsers.
FC="$FF -fsanitize=fuzzer-no-link"
"${CXX:-clang++}" $FF -c mayhem/lsan_off.cc -o mayhem/build/fuzz/lsan_off.o
DEC_O=""; for f in $DEC; do DEC_O="$DEC_O $(obj mayhem/build/fuzz "$FC" $f)"; done
# efi_rand() reads the firmware clock; rename it so the shim's deterministic one is used.
CFG_O=""; for f in $CFG; do CFG_O="$CFG_O $(obj mayhem/build/fuzz "$FC" $f)"; done
CFG_O="$CFG_O $(obj mayhem/build/fuzz "$FC" $S/core/efi_helpers.c -Defi_rand=real_efi_rand)"
SHIM_O=$(obj mayhem/build/fuzz "$FC" mayhem/shim.c)
SHIMC_O=$(obj mayhem/build/fuzz "$FC" mayhem/shim_config.c)

build_harness() { # name objs...
  local name="$1"; shift
  local h; h=$(obj mayhem/build/fuzz "$FC" "mayhem/$name.c")
  $CC $FF $LIB_FUZZING_ENGINE $h "$@" mayhem/build/fuzz/lsan_off.o -o "$SRC/$name"
  $CC $FF "$STANDALONE_FUZZ_MAIN" $h "$@" mayhem/build/fuzz/lsan_off.o -o "$SRC/$name-standalone"
}
for t in png gif mp4 vbg; do build_harness fuzz_$t $DEC_O $SHIM_O; done
build_harness fuzz_config $CFG_O $SHIMC_O

# ---- test build (project's normal flags: no sanitizers) -------------------------------------------
TF="-O2 $COVERAGE_FLAGS"
T_O=""
for f in $DEC $CFG; do T_O="$T_O $(obj mayhem/build/test "$TF" $f)"; done
T_O="$T_O $(obj mayhem/build/test "$TF" $S/core/efi_helpers.c -Defi_rand=real_efi_rand)"
T_O="$T_O $(obj mayhem/build/test "$TF" mayhem/shim_config.c)"
T_O="$T_O $(obj mayhem/build/test "$TF" mayhem/selftest.c)"
$CC $TF $T_O -o "$SRC/selftest"
