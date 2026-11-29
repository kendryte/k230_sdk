# Userapps Source Analysis

## Scope
- Source root: `mpp/userapps`
- Excluded directories: `fuzz_test`, `unit_test`
- Included extensions: `.c`, `.cpp`, `.cc`, `.py`

## Summary
- Total source files: 1294
- C files: 1270
- C++ files: 24
- Python files: 0
- Root-level files: 0
- sample/ files: 96
- src/ files: 1198

## Top-Level Breakdown
- src: 1198
- sample: 96

## Largest Subtrees
- src/vicap: 1166
- sample/sample_cipher: 9
- src/vg_lite: 8
- src/sensor: 6
- sample/fastboot_app: 5
- sample/sample_audio: 5
- sample/sample_dpu_vo: 5
- sample/sample_face_ae: 5
- sample/sample_face_detect: 5
- sample/sample_triple_camera_facedetect: 5
- sample/sample_dw200: 4
- sample/sample_vdd_r: 4

## Host-Side Harness Notes
- The current gtest harness validates generated source inventory and summary statistics.
- It also executes host-side unit tests for the reusable common/json framework sources under userapps/src.
- Most sample applications and MPI-facing wrappers still require hardware or platform shims before executable unit tests are practical.
- The next host-buildable focus should stay on additional utility/framework code with minimal device coupling.

## Path Resolution Note
- Requested path `main_sw/mpp/userapps` was not present in this workspace.
- This scaffold targets `mpp/userapps`.
