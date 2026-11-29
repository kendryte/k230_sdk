# Source Analysis Summary

Analyzed path: `mpp/userapps`

## Inventory

- Total source files: `1294`
- C files: `1270`
- C++ files: `24` (`20` `.cc`, `4` `.cpp`)
- Python files: `0`
- Files under `src/`: `1198`
- Files under `sample/`: `96`

## Layout

- `src/vicap/src/isp`: `1162` source files
  This is the dominant subsystem and contains most of the ISP framework, control logic, and driver glue.
- `src/sensor/dewarp/k230dwmapgen`: `4` source files
  This is a self-contained geometry/mapping library and is practical for host fuzzing.
- `sample/sample_dw200`: standalone sample parser code plus vendored `cJSON`.
- Top-level MPI wrappers such as `src/venc/mpi_venc.c`, `src/vb/mpi_vb.c`, `src/sys/mpi_sys.c`, `src/vdec/mpi_vdec.c`, `src/vo/mpi_vo.c`
  These are thin user-space interfaces around device APIs and are poor direct libFuzzer targets on a host machine because they depend on target-side ioctls, memory allocators, and hardware state.

## Fuzzing Prioritization

The full tree was analyzed by language and subsystem, then reduced to components that satisfy both of these conditions:

1. They accept attacker-controlled structured input.
2. They can be compiled and exercised on a host toolchain without target hardware.

Selected targets:

- `src/vicap/src/isp/sdk/t_frameworks/t_json_c`
  Reason: custom JSON parser, nested object/array handling, dynamic allocation, stringify path.
- `sample/sample_dw200/cJSON.c`
  Reason: widely reused parser surface, exposed by sample configuration loading.
- `src/sensor/dewarp/k230dwmapgen/src/basic.cpp`
- `src/sensor/dewarp/k230dwmapgen/src/DewarpMap.cpp`
  Reason: math-heavy map generation with many parameter combinations, array indexing, and output buffer writes.

Deferred targets:

- `src/vicap/src/isp` driver and framework layers outside `t_json_c`
  Reason: large dependency surface and strong coupling to target runtime.
- MPI modules under `src/*/mpi_*.c`
  Reason: mostly ioctl wrappers rather than parser-heavy logic.
- Sample applications that open files, MMZ/VB buffers, or hardware devices
  Reason: target environment dependencies dominate execution.

## Added Harnesses

- `targets/tjson_reader_fuzzer.c`
- `targets/cjson_fuzzer.c`
- `targets/dewarp_map_fuzzer.cc`

These harnesses are compiled by `fuzz_compile.sh` and emit binaries into `out/`.
