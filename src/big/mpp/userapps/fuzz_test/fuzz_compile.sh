#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
USERAPPS_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
OUT_DIR="${SCRIPT_DIR}/out"
TARGETS_DIR="${SCRIPT_DIR}/targets"
CORPUS_DIR="${SCRIPT_DIR}/corpus"

CC="${CC:-clang}"
CXX="${CXX:-clang++}"
HOST_GXX="${HOST_GXX:-g++}"
OS_NAME="$(uname -s)"
LLVM_PREFIX=""
PLATFORM_DEFINES=()

if [[ "${OS_NAME}" == "Linux" ]]; then
  PLATFORM_DEFINES=(-DLINUX)
fi

COMMON_SANITIZERS="-fsanitize=fuzzer,address,undefined,signed-integer-overflow,null,bounds,pointer-overflow,unsigned-integer-overflow,leak,integer"
#COMMON_SANITIZERS="-fsanitize=fuzzer,address,undefined"
CFLAGS=(
  "${PLATFORM_DEFINES[@]}"
  -g
  -O1
  -fno-omit-frame-pointer
  -fno-sanitize-recover=all
  "${COMMON_SANITIZERS}"
)
CXXFLAGS=(
  "${PLATFORM_DEFINES[@]}"
  -std=c++17
  -g
  -O1
  -fno-omit-frame-pointer
  -fno-sanitize-recover=all
  "${COMMON_SANITIZERS}"
)

STDLIB_FLAGS=()
CXX_STDLIB_INCLUDE_FLAGS=()

log() {
  printf '[fuzz_compile] %s\n' "$*"
}

die() {
  printf '[fuzz_compile] %s\n' "$*" >&2
  exit 1
}

have_command() {
  command -v "$1" >/dev/null 2>&1
}

run_as_root() {
  if [[ "$(id -u)" -eq 0 ]]; then
    "$@"
    return
  fi

  if have_command sudo; then
    sudo "$@"
    return
  fi

  die "Package installation requires root privileges or sudo."
}

resolve_compilers() {
  if ! have_command "${CC}" && have_command clang; then
    CC="clang"
  fi

  if ! have_command "${CXX}" && have_command clang++; then
    CXX="clang++"
  fi

  if [[ -n "${LLVM_PREFIX}" ]]; then
    if ! have_command "${CC}" && [[ -x "${LLVM_PREFIX}/bin/clang" ]]; then
      CC="${LLVM_PREFIX}/bin/clang"
    fi
    if ! have_command "${CXX}" && [[ -x "${LLVM_PREFIX}/bin/clang++" ]]; then
      CXX="${LLVM_PREFIX}/bin/clang++"
    fi
  fi
}

install_with_apt() {
  log "Installing clang and g++ with apt-get"
  run_as_root apt-get update
  run_as_root env DEBIAN_FRONTEND=noninteractive \
    apt-get install -y clang g++
}

install_with_dnf() {
  log "Installing clang and gcc-c++ with dnf"
  run_as_root dnf install -y clang gcc-c++
}

install_with_yum() {
  log "Installing clang and gcc-c++ with yum"
  run_as_root yum install -y clang gcc-c++
}

install_with_pacman() {
  log "Installing clang and gcc with pacman"
  run_as_root pacman -Sy --noconfirm clang gcc
}

install_with_zypper() {
  log "Installing clang and gcc-c++ with zypper"
  run_as_root zypper --non-interactive install clang gcc-c++
}

install_with_apk() {
  log "Installing clang and g++ with apk"
  run_as_root apk add clang g++
}

install_with_brew() {
  log "Installing llvm with Homebrew"
  brew install llvm
  LLVM_PREFIX="$(brew --prefix llvm)"
}

ensure_toolchain() {
  resolve_compilers

  local needs_install=0
  if ! have_command "${CC}"; then
    needs_install=1
  fi
  if ! have_command "${CXX}"; then
    needs_install=1
  fi
  if [[ "${OS_NAME}" == "Linux" ]] && ! have_command "${HOST_GXX}"; then
    needs_install=1
  fi

  if (( needs_install == 0 )); then
    return
  fi

  log "clang/clang++ toolchain not fully available; attempting installation"

  if have_command apt-get; then
    install_with_apt
  elif have_command dnf; then
    install_with_dnf
  elif have_command yum; then
    install_with_yum
  elif have_command pacman; then
    install_with_pacman
  elif have_command zypper; then
    install_with_zypper
  elif have_command apk; then
    install_with_apk
  elif have_command brew; then
    install_with_brew
  else
    die "Unsupported package manager. Install clang, clang++, and a C++ standard library toolchain manually."
  fi

  resolve_compilers

  have_command "${CC}" || die "Unable to locate '${CC}' after installation."
  have_command "${CXX}" || die "Unable to locate '${CXX}' after installation."
  if [[ "${OS_NAME}" == "Linux" ]]; then
    have_command "${HOST_GXX}" || die "Unable to locate '${HOST_GXX}' after installation."
  fi
}

configure_stdlib_support() {
  STDLIB_FLAGS=()
  CXX_STDLIB_INCLUDE_FLAGS=()

  if [[ "${OS_NAME}" != "Linux" ]]; then
    return
  fi

  if ! have_command "${HOST_GXX}"; then
    return
  fi

  local libstdcpp_path=""
  libstdcpp_path="$("${HOST_GXX}" -print-file-name=libstdc++.so 2>/dev/null || true)"
  if [[ -n "${libstdcpp_path}" && "${libstdcpp_path}" != "libstdc++.so" ]]; then
    STDLIB_FLAGS=(-L"$(dirname "${libstdcpp_path}")" -lstdc++)
  fi

  local gcc_version=""
  local gcc_version_short=""
  local gcc_machine=""
  gcc_version="$("${HOST_GXX}" -dumpfullversion -dumpversion 2>/dev/null || "${HOST_GXX}" -dumpversion 2>/dev/null || true)"
  gcc_version_short="$("${HOST_GXX}" -dumpversion 2>/dev/null || true)"
  gcc_machine="$("${HOST_GXX}" -dumpmachine 2>/dev/null || true)"

  local candidate_versions=()
  if [[ -n "${gcc_version}" ]]; then
    candidate_versions+=("${gcc_version}")
  fi
  if [[ -n "${gcc_version_short}" && "${gcc_version_short}" != "${gcc_version}" ]]; then
    candidate_versions+=("${gcc_version_short}")
  fi

  local seen_dirs=()
  local version=""
  local include_dir=""
  for version in "${candidate_versions[@]}"; do
    if [[ -z "${version}" ]]; then
      continue
    fi

    local candidate_dirs=(
      "/usr/include/c++/${version}"
    )

    if [[ -n "${gcc_machine}" ]]; then
      candidate_dirs+=("/usr/include/${gcc_machine}/c++/${version}")
    fi

    for include_dir in "${candidate_dirs[@]}"; do
      if [[ -d "${include_dir}" && ! " ${seen_dirs[*]} " =~ " ${include_dir} " ]]; then
        CXX_STDLIB_INCLUDE_FLAGS+=(-isystem "${include_dir}")
        seen_dirs+=("${include_dir}")
      fi
    done
  done
}

ensure_toolchain
configure_stdlib_support

log "Using CC=${CC}"
log "Using CXX=${CXX}"

mkdir -p "${OUT_DIR}" \
         "${CORPUS_DIR}/tjson_reader" \
         "${CORPUS_DIR}/cjson" \
         "${CORPUS_DIR}/dewarp_map"

TJSON_ROOT="${USERAPPS_ROOT}/src/vicap/src/isp/sdk/t_frameworks/t_json_c"
TCOMMON_ROOT="${USERAPPS_ROOT}/src/vicap/src/isp/sdk/t_frameworks/t_common_c"
SDK_ROOT="${USERAPPS_ROOT}/src/vicap/src/isp/sdk"
OSLAYER_ROOT="${SDK_ROOT}/units/oslayer"
DWMAP_ROOT="${USERAPPS_ROOT}/src/sensor/dewarp/k230dwmapgen"
SAMPLE_DW200_ROOT="${USERAPPS_ROOT}/sample/sample_dw200"

mapfile -t TJSON_SOURCES < <(find "${TJSON_ROOT}/source" -maxdepth 1 -type f -name '*.c' | sort)
mapfile -t TCOMMON_SOURCES < <(find "${TCOMMON_ROOT}/source" -maxdepth 1 -type f -name '*.c' | sort)
mapfile -t OSLAYER_SOURCES < <(find "${OSLAYER_ROOT}/source" -maxdepth 1 -type f \( -name 'oslayer_linux.c' -o -name 'oslayer_generic.c' \) | sort)

echo "[1/3] Building tjson_reader_fuzzer"
"${CC}" "${CFLAGS[@]}" \
  -I"${TJSON_ROOT}/include" \
  -I"${TCOMMON_ROOT}/include" \
  -I"${SDK_ROOT}/include" \
  -I"${SDK_ROOT}/include/oslayer" \
  "${TARGETS_DIR}/tjson_reader_fuzzer.c" \
  "${TJSON_SOURCES[@]}" \
  "${TCOMMON_SOURCES[@]}" \
  "${OSLAYER_SOURCES[@]}" \
  -lm \
  -pthread \
  "${STDLIB_FLAGS[@]}" \
  -o "${OUT_DIR}/tjson_reader_fuzzer"

echo "[2/3] Building cjson_fuzzer"
"${CC}" "${CFLAGS[@]}" \
  -I"${SAMPLE_DW200_ROOT}" \
  "${TARGETS_DIR}/cjson_fuzzer.c" \
  "${SAMPLE_DW200_ROOT}/cJSON.c" \
  -lm \
  "${STDLIB_FLAGS[@]}" \
  -o "${OUT_DIR}/cjson_fuzzer"

echo "[3/3] Building dewarp_map_fuzzer"
"${CXX}" "${CXXFLAGS[@]}" \
  "${CXX_STDLIB_INCLUDE_FLAGS[@]}" \
  -I"${DWMAP_ROOT}/include" \
  -I"${DWMAP_ROOT}/src" \
  "${TARGETS_DIR}/dewarp_map_fuzzer.cc" \
  "${DWMAP_ROOT}/src/basic.cpp" \
  "${DWMAP_ROOT}/src/DewarpMap.cpp" \
  -lm \
  "${STDLIB_FLAGS[@]}" \
  -o "${OUT_DIR}/dewarp_map_fuzzer"

cat <<EOF
Build complete.

Binaries:
  ${OUT_DIR}/tjson_reader_fuzzer
  ${OUT_DIR}/cjson_fuzzer
  ${OUT_DIR}/dewarp_map_fuzzer

Suggested runs:
  ${OUT_DIR}/tjson_reader_fuzzer ${CORPUS_DIR}/tjson_reader -max_total_time=60
  ${OUT_DIR}/cjson_fuzzer ${CORPUS_DIR}/cjson -max_total_time=60
  ${OUT_DIR}/dewarp_map_fuzzer ${CORPUS_DIR}/dewarp_map -max_total_time=60
EOF
