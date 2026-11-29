#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
UNIT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
SOURCE_ROOT="${SOURCE_ROOT:-$(cd "${UNIT_ROOT}/.." && pwd)}"

CATALOG_OUT="${UNIT_ROOT}/ALL_SOURCE_UNIT_TEST_SUGGESTIONS.md"
ANALYSIS_OUT="${UNIT_ROOT}/SOURCE_ANALYSIS.md"

if [[ ! -d "${SOURCE_ROOT}" ]]; then
    echo "ERROR: SOURCE_ROOT not found: ${SOURCE_ROOT}" >&2
    exit 1
fi

language_for() {
    local rel="$1"
    case "${rel}" in
        *.c) echo "C" ;;
        *.cpp|*.cc) echo "C++" ;;
        *.py) echo "Python" ;;
        *) echo "Unknown" ;;
    esac
}

area_for() {
    local rel="$1"
    case "${rel}" in
        sample/*) echo "sample app" ;;
        src/vicap/src/isp/sdk/t_frameworks/t_common_c/*) echo "common framework" ;;
        src/vicap/src/isp/sdk/t_frameworks/t_json_c/*) echo "json framework" ;;
        src/vicap/src/isp/sdk/t_database_c/*) echo "database framework" ;;
        src/vicap/src/isp/sdk/units/*) echo "isp unit" ;;
        src/vicap/*) echo "vicap" ;;
        src/sensor/*) echo "sensor" ;;
        src/vg_lite/*) echo "vg_lite" ;;
        src/*) echo "mpi wrapper" ;;
        *) echo "root utility" ;;
    esac
}

suggestion_for() {
    local rel="$1"
    case "${rel}" in
        *.py)
            echo "Python module tests: importability, syntax validity, CLI behavior, and error handling." ;;
        sample/*)
            echo "Sample smoke tests with mocked MPI/HAL boundaries: argument handling, init/cleanup order, and failure-path reporting." ;;
        src/vicap/src/isp/sdk/t_frameworks/t_common_c/*)
            echo "Pure utility/data-structure tests: ownership, boundary values, queue/list behavior, string helpers, and error propagation." ;;
        src/vicap/src/isp/sdk/t_frameworks/t_json_c/*|json_reader.c|json_value.c)
            echo "JSON parser/writer tests: valid/invalid input coverage, round-trip behavior, and memory-lifetime edge cases." ;;
        common_dqueue.c)
            echo "Queue API tests: push/pop ordering, empty-queue behavior, cleanup semantics, and delete-handler coverage." ;;
        basic.cpp|DewarpMap.cpp|DewarpMap.c|src/sensor/dewarp/k230dwmapgen/*|sample/sample_dw200/*)
            echo "Math and dewarp regression tests with golden vectors, malformed config inputs, and size/boundary checks." ;;
        src/*/mpi_*.c|src/vicap/src/*.c|src/vicap/src/*/*.c|src/sensor/*.c)
            echo "MPI/API contract tests with mocked device calls: parameter validation, state transitions, and translated error returns." ;;
        src/vg_lite/*)
            echo "Graphics helper tests with host shims: parameter validation, buffer bounds, and deterministic transformation behavior." ;;
        *)
            echo "Compile/smoke coverage plus API contract tests for normal, boundary, and failure paths." ;;
    esac
}

priority_for() {
    local rel="$1"
    case "${rel}" in
        common_dqueue.c|json_reader.c|json_value.c) echo "High" ;;
        src/vicap/src/isp/sdk/t_frameworks/t_common_c/*|src/vicap/src/isp/sdk/t_frameworks/t_json_c/*) echo "High" ;;
        src/*/mpi_*.c|src/sensor/*.c|src/vicap/*|src/vg_lite/*) echo "Medium" ;;
        sample/*) echo "Low" ;;
        *.py) echo "Medium" ;;
        *) echo "Low" ;;
    esac
}

subtree_key_for() {
    local rel="$1"
    local first second
    IFS=/ read -r first second _ <<< "${rel}"

    if [[ -z "${first}" ]]; then
        echo "[root]"
    elif [[ -z "${second}" ]]; then
        echo "${first}"
    else
        echo "${first}/${second}"
    fi
}

mapfile -t sources < <(
    find "${SOURCE_ROOT}" \
        \( -path "${SOURCE_ROOT}/fuzz_test" -o -path "${SOURCE_ROOT}/unit_test" \) -prune -o \
        -type f \( -name '*.c' -o -name '*.cpp' -o -name '*.cc' -o -name '*.py' \) -print |
        sort
)

count_c=0
count_cpp=0
count_py=0
root_count=0
sample_count=0
src_count=0

declare -A top_level_counts=()
declare -A subtree_counts=()

for src in "${sources[@]}"; do
    rel="${src#${SOURCE_ROOT}/}"

    case "${rel}" in
        *.c) ((++count_c)) ;;
        *.cpp|*.cc) ((++count_cpp)) ;;
        *.py) ((++count_py)) ;;
    esac

    case "${rel}" in
        */*)
            top="${rel%%/*}"
            ((top_level_counts["${top}"] += 1))
            ;;
        *)
            ((++root_count))
            ((top_level_counts["[root]"] += 1))
            ;;
    esac

    case "${rel}" in
        sample/*) ((++sample_count)) ;;
        src/*) ((++src_count)) ;;
    esac

    subtree_key="$(subtree_key_for "${rel}")"
    ((subtree_counts["${subtree_key}"] += 1))
done

{
    echo "# Userapps Source-Wide Unit Test Suggestions"
    echo
    echo "Auto-generated on $(date -u +'%Y-%m-%d %H:%M:%S UTC')."
    echo
    echo "Analyzed root: \`${SOURCE_ROOT}\`"
    echo
    echo "Excluded directories: \`fuzz_test\`, \`unit_test\`"
    echo
    echo "| Source File | Language | Area | Suggested Unit Test Focus | Priority |"
    echo "| --- | --- | --- | --- | --- |"

    for src in "${sources[@]}"; do
        rel="${src#${SOURCE_ROOT}/}"
        printf '| `%s` | %s | %s | %s | %s |\n' \
            "${rel}" \
            "$(language_for "${rel}")" \
            "$(area_for "${rel}")" \
            "$(suggestion_for "${rel}")" \
            "$(priority_for "${rel}")"
    done

    echo
    echo "Total source files covered: ${#sources[@]}"
    echo "Language breakdown: C=${count_c}, C++=${count_cpp}, Python=${count_py}"
    echo
    echo "## Current runnable gtests in this scaffold"
    echo "- Source catalog coverage and metadata validation"
    echo "- Source analysis summary validation"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_dqueue.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_buffer.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_buffer_queue.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_map.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_memory_stream.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_semaphore.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_string.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/json_path.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/json_utility.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/json_value.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/json_reader.c"
    echo "- src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/json_writer.c"
    echo
    echo "## Recommended first executable source targets"
    echo "1. src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_convert.c"
    echo "2. src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_base64.c"
    echo "3. src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_session.c"
    echo "4. src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_file_system.c"
    echo "5. src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/t_json.c"
} > "${CATALOG_OUT}"

mapfile -t top_lines < <(
    for key in "${!top_level_counts[@]}"; do
        printf '%s\t%d\n' "${key}" "${top_level_counts["${key}"]}"
    done | sort -k2,2nr -k1,1 | head -n 10
)

mapfile -t subtree_lines < <(
    for key in "${!subtree_counts[@]}"; do
        printf '%s\t%d\n' "${key}" "${subtree_counts["${key}"]}"
    done | sort -k2,2nr -k1,1 | head -n 12
)

{
    echo "# Userapps Source Analysis"
    echo
    echo "Auto-generated on $(date -u +'%Y-%m-%d %H:%M:%S UTC')."
    echo
    echo "## Scope"
    echo "- Source root: \`${SOURCE_ROOT}\`"
    echo "- Excluded directories: \`fuzz_test\`, \`unit_test\`"
    echo "- Included extensions: \`.c\`, \`.cpp\`, \`.cc\`, \`.py\`"
    echo
    echo "## Summary"
    echo "- Total source files: ${#sources[@]}"
    echo "- C files: ${count_c}"
    echo "- C++ files: ${count_cpp}"
    echo "- Python files: ${count_py}"
    echo "- Root-level files: ${root_count}"
    echo "- sample/ files: ${sample_count}"
    echo "- src/ files: ${src_count}"
    echo
    echo "## Top-Level Breakdown"
    for line in "${top_lines[@]}"; do
        key="${line%%$'\t'*}"
        value="${line##*$'\t'}"
        echo "- ${key}: ${value}"
    done
    echo
    echo "## Largest Subtrees"
    for line in "${subtree_lines[@]}"; do
        key="${line%%$'\t'*}"
        value="${line##*$'\t'}"
        echo "- ${key}: ${value}"
    done
    echo
    echo "## Host-Side Harness Notes"
    echo "- The current gtest harness validates generated source inventory and summary statistics."
    echo "- It also executes host-side unit tests for the reusable common/json framework sources under userapps/src."
    echo "- Most sample applications and MPI-facing wrappers still require hardware or platform shims before executable unit tests are practical."
    echo "- The next host-buildable focus should stay on additional utility/framework code with minimal device coupling."
    echo
    echo "## Path Resolution Note"
    echo "- Requested path \`main_sw/mpp/userapps\` was not present in this workspace."
    echo "- This scaffold targets \`${SOURCE_ROOT}\`."
} > "${ANALYSIS_OUT}"

echo "Generated:"
echo "  ${CATALOG_OUT}"
echo "  ${ANALYSIS_OUT}"
