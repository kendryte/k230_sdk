# unit_test

This directory contains a GoogleTest-based scaffold for sources under:

`mpp/userapps`

Excluded directories:
- `fuzz_test`
- `unit_test`

The original request referenced `mpp/userapps`, but that path is not
present in this workspace. This scaffold therefore targets the existing
`mpp/userapps` tree.

## What this scaffold does

- Generates a full source catalog for every `.c`, `.cpp`, `.cc`, and `.py`
  file under `userapps`
- Generates a summary analysis with counts and hotspot directories
- Builds a host-side GoogleTest harness that validates the generated analysis
  artifacts against the real source tree

## Current runnable coverage

The current executable tests are analysis/inventory tests:

- `tests/test_source_catalog.cpp`
- `tests/test_source_analysis.cpp`
- `tests/test_src_buffer_map_framework.cpp`
- `tests/test_src_common_framework.cpp`
- `tests/test_src_json_framework.cpp`
- `tests/test_src_json_path_writer.cpp`

Runnable source-level coverage currently targets:

- `src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_dqueue.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_buffer.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_buffer_queue.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_map.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_memory_stream.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_semaphore.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_string.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/json_path.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/json_utility.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/json_value.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/json_reader.c`
- `src/vicap/src/isp/sdk/t_frameworks/t_json_c/source/json_writer.c`

Most remaining files in `userapps` are still hardware-facing samples, driver
wrappers, or ISP SDK code that require additional platform shims before they
can be executed meaningfully on the host.

## Build with Make

The unit-test harness now builds through `make`:

```bash
cd mpp/userapps/unit_test
make
```

If `googletest/` is not present under `unit_test`, the Makefile will try to
clone GoogleTest `v1.14.0` into that local directory on first use.

The compiled test binary is written to:

`build/bin/userapps_unit_tests`

To compile and then execute the tests in one step:

```bash
make test
```

Optional build flags still work as make variables:

```bash
RUN_TESTS=1 make
ENABLE_COVERAGE=1 make coverage
make test TEST_ARGS='--gtest_filter=Suite.Name'
```
