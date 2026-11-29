# K230 MPP Userapps Fuzz Test

This folder contains host-side libFuzzer targets for code under `mpp/userapps`.

Targets included:
- `tjson_reader_fuzzer`: fuzzes the in-tree `t_json_c` parser and stringify path.
- `cjson_fuzzer`: fuzzes the vendored `cJSON` parser and renderer used by `sample_dw200`.
- `dewarp_map_fuzzer`: fuzzes the standalone dewarp map generation code in `src/sensor/dewarp/k230dwmapgen`.

Build:

```bash
cd mpp/userapps/fuzz_test
./fuzz_compile.sh
```

If `clang` or `clang++` is missing, `fuzz_compile.sh` now attempts to install the required toolchain automatically by using the local package manager. On Linux it also ensures a usable C++ standard library toolchain is present for linking the fuzzers.

Run examples:

```bash
./out/tjson_reader_fuzzer ./corpus/tjson_reader
./out/cjson_fuzzer ./corpus/cjson
./out/dewarp_map_fuzzer ./corpus/dewarp_map
```

Notes:
- The userapps tree contains no Python sources at this path.
- Most of the codebase is hardware-facing MPI and ISP code that depends on target drivers, so this fuzz suite focuses on host-buildable parser and math-heavy components.
- Source inventory and prioritization are documented in `SOURCE_ANALYSIS.md`.
