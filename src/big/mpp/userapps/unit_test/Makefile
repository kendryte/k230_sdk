SHELL := /bin/bash

UNIT_TEST_DIR := $(shell pwd)
UNIT_ROOT := $(UNIT_TEST_DIR)
SOURCE_ROOT ?= $(abspath $(UNIT_ROOT)/..)
BUILD_DIR ?= $(UNIT_ROOT)/build
GTEST_DIR ?= $(UNIT_TEST_DIR)/googletest

RUN_TESTS ?= 0
ENABLE_COVERAGE ?= 0
TEST_ARGS ?=

CXX ?= g++
CC ?= gcc
AR ?= ar

OBJ_DIR := $(BUILD_DIR)/obj
BIN_DIR := $(BUILD_DIR)/bin
LIB_DIR := $(BUILD_DIR)/lib
TEST_BINARY := $(BIN_DIR)/userapps_unit_tests

USER_GTEST_ROOT := $(strip $(GTEST_ROOT))
LOCAL_GTEST_ROOT := $(GTEST_DIR)/googletest
GTEST_EXISTS := $(shell test -d "$(GTEST_DIR)" && echo yes)
ifeq ($(USER_GTEST_ROOT),)
    ifeq ($(GTEST_EXISTS),)
        $(info Google Test not found. Cloning from GitHub...)
        $(shell git clone --depth 1 --branch v1.14.0 https://github.com/google/googletest.git "$(GTEST_DIR)" >/dev/null 2>&1)
    endif
endif

SYSTEM_SOURCE_GTEST_ROOT :=
ifneq ($(wildcard /usr/src/googletest/googletest/src/gtest-all.cc),)
SYSTEM_SOURCE_GTEST_ROOT := /usr/src/googletest/googletest
else ifneq ($(wildcard /usr/src/gtest/src/gtest-all.cc),)
SYSTEM_SOURCE_GTEST_ROOT := /usr/src/gtest
endif

SYSTEM_GTEST_INCLUDE := $(firstword $(wildcard /usr/local/include/gtest/gtest.h /usr/include/gtest/gtest.h))
SYSTEM_GTEST_INCLUDE_DIR := $(patsubst %/gtest/gtest.h,%,$(SYSTEM_GTEST_INCLUDE))
SYSTEM_GTEST_MAIN_LIB := $(firstword $(wildcard /usr/local/lib/libgtest_main.a /usr/lib/x86_64-linux-gnu/libgtest_main.a /usr/lib/libgtest_main.a))
SYSTEM_GTEST_LIB := $(firstword $(wildcard /usr/local/lib/libgtest.a /usr/lib/x86_64-linux-gnu/libgtest.a /usr/lib/libgtest.a))

ifeq ($(USER_GTEST_ROOT),)
ifneq ($(wildcard $(LOCAL_GTEST_ROOT)/src/gtest-all.cc),)
GTEST_MODE := source
GTEST_ROOT_RESOLVED := $(LOCAL_GTEST_ROOT)
else
ifneq ($(SYSTEM_SOURCE_GTEST_ROOT),)
GTEST_MODE := source
GTEST_ROOT_RESOLVED := $(SYSTEM_SOURCE_GTEST_ROOT)
else
ifneq ($(SYSTEM_GTEST_INCLUDE_DIR),)
ifneq ($(SYSTEM_GTEST_MAIN_LIB),)
ifneq ($(SYSTEM_GTEST_LIB),)
GTEST_MODE := system
endif
endif
endif
endif
endif
else
ifneq ($(wildcard $(USER_GTEST_ROOT)/src/gtest-all.cc),)
GTEST_MODE := source
GTEST_ROOT_RESOLVED := $(USER_GTEST_ROOT)
else
$(error invalid GTEST_ROOT: $(USER_GTEST_ROOT))
endif
endif

ifeq ($(GTEST_MODE),)
$(error failed to locate Google Test. Clone it into $(GTEST_DIR) or set GTEST_ROOT=/path/to/googletest)
endif

ifeq ($(GTEST_MODE),source)
GTEST_INCLUDE_DIR := $(GTEST_ROOT_RESOLVED)/include
GTEST_SOURCE_SENTINEL := $(GTEST_ROOT_RESOLVED)/src/gtest-all.cc
GTEST_LIB := $(LIB_DIR)/libgtest.a
GTEST_MAIN_LIB := $(LIB_DIR)/libgtest_main.a
GTEST_BUILD_DEPS := $(GTEST_LIB) $(GTEST_MAIN_LIB)
else
GTEST_INCLUDE_DIR := $(SYSTEM_GTEST_INCLUDE_DIR)
GTEST_LIB := $(SYSTEM_GTEST_LIB)
GTEST_MAIN_LIB := $(SYSTEM_GTEST_MAIN_LIB)
GTEST_BUILD_DEPS :=
endif

COMMON_CFLAGS := -std=gnu11 -fgnu89-inline -O2 -Wall -Wextra -pthread
COMMON_CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -pthread
COMMON_INCLUDE_FLAGS := \
	-I$(SOURCE_ROOT)/src/vicap/src/isp/sdk/t_frameworks/t_common_c/include \
	-I$(SOURCE_ROOT)/src/vicap/src/isp/sdk/t_frameworks/t_json_c/include
COMMON_DEFINES := \
	-DUSERAPPS_SOURCE_ROOT=\"$(SOURCE_ROOT)\" \
	-DUSERAPPS_UNIT_TEST_ROOT=\"$(UNIT_ROOT)\"

ifeq ($(ENABLE_COVERAGE),1)
COMMON_CFLAGS += -fprofile-arcs -ftest-coverage -fno-inline
COMMON_CXXFLAGS += -fprofile-arcs -ftest-coverage -fno-inline
LDLIBS_COVERAGE := -fprofile-arcs -ftest-coverage
endif

C_WRAPPER_SOURCES := \
	$(UNIT_ROOT)/src/host_common_base64.c \
	$(UNIT_ROOT)/src/host_common_buffer.c \
	$(UNIT_ROOT)/src/host_common_buffer_queue.c \
	$(UNIT_ROOT)/src/host_common_convert.c \
	$(UNIT_ROOT)/src/host_common_dqueue.c \
	$(UNIT_ROOT)/src/host_common_error.c \
	$(UNIT_ROOT)/src/host_common_logger.c \
	$(UNIT_ROOT)/src/host_common_map.c \
	$(UNIT_ROOT)/src/host_common_memory_stream.c \
	$(UNIT_ROOT)/src/host_common_process.c \
	$(UNIT_ROOT)/src/host_common_semaphore.c \
	$(UNIT_ROOT)/src/host_common_string.c \
	$(UNIT_ROOT)/src/host_common_time.c \
	$(UNIT_ROOT)/src/host_common_tracer.c \
	$(UNIT_ROOT)/src/host_json_path.c \
	$(UNIT_ROOT)/src/host_json_reader.c \
	$(UNIT_ROOT)/src/host_json_utility.c \
	$(UNIT_ROOT)/src/host_json_value.c \
	$(UNIT_ROOT)/src/host_json_writer.c

TEST_SOURCES := \
	$(UNIT_ROOT)/tests/test_runtime_support.cpp \
	$(UNIT_ROOT)/tests/test_source_catalog.cpp \
	$(UNIT_ROOT)/tests/test_source_analysis.cpp \
	$(UNIT_ROOT)/tests/test_src_buffer_map_framework.cpp \
	$(UNIT_ROOT)/tests/test_src_common_base64_convert.cpp \
	$(UNIT_ROOT)/tests/test_src_common_framework.cpp \
	$(UNIT_ROOT)/tests/test_src_death_tests.cpp \
	$(UNIT_ROOT)/tests/test_src_json_framework.cpp \
	$(UNIT_ROOT)/tests/test_src_json_path_writer.cpp \
	$(UNIT_ROOT)/tests/test_src_json_value_complete.cpp \
	$(UNIT_ROOT)/tests/test_src_json_writer_complete.cpp \
	$(UNIT_ROOT)/tests/test_src_parameterized_tests.cpp \
	$(UNIT_ROOT)/tests/test_src_stress_tests.cpp

C_OBJECTS := $(patsubst $(UNIT_ROOT)/src/%.c,$(OBJ_DIR)/%.o,$(C_WRAPPER_SOURCES))
TEST_OBJECTS := $(patsubst $(UNIT_ROOT)/tests/%.cpp,$(OBJ_DIR)/%.o,$(TEST_SOURCES))
ALL_OBJECTS := $(C_OBJECTS) $(TEST_OBJECTS)

.PHONY: all build clean catalog test coverage coverage-report info maybe-run help

all: info catalog build maybe-run

build: check-env $(TEST_BINARY)

info:
	@echo "Using SOURCE_ROOT: $(SOURCE_ROOT)"
	@echo "Using BUILD_DIR: $(BUILD_DIR)"
	@echo "Using GTEST_DIR: $(GTEST_DIR)"
	@echo "Using GTEST mode: $(GTEST_MODE)"
ifeq ($(GTEST_MODE),source)
	@echo "Using GTEST_ROOT: $(GTEST_ROOT_RESOLVED)"
else
	@echo "Using GTEST include: $(GTEST_INCLUDE_DIR)"
	@echo "Using GTEST libs:"
	@echo "  $(GTEST_MAIN_LIB)"
	@echo "  $(GTEST_LIB)"
endif
ifeq ($(ENABLE_COVERAGE),1)
	@echo "Coverage reporting: ENABLED"
endif

check-env:
	@if [[ ! -d "$(SOURCE_ROOT)" ]]; then \
		echo "ERROR: SOURCE_ROOT not found: $(SOURCE_ROOT)" >&2; \
		exit 1; \
	fi
	@if [[ -z "$(BUILD_DIR)" || "$(BUILD_DIR)" == "/" ]]; then \
		echo "ERROR: invalid BUILD_DIR: $(BUILD_DIR)" >&2; \
		exit 1; \
	fi

$(BUILD_DIR) $(OBJ_DIR) $(BIN_DIR) $(LIB_DIR):
	@mkdir -p "$@"

catalog: check-env | $(BUILD_DIR)
	@echo "[catalog] Regenerating source analysis artifacts"
	@"$(UNIT_ROOT)/scripts/generate_source_catalog.sh"

ifeq ($(GTEST_MODE),source)
$(GTEST_SOURCE_SENTINEL):
	@test -f "$@" || { \
		echo "ERROR: Google Test source not found at $(GTEST_ROOT_RESOLVED)." >&2; \
		echo "Clone it into $(GTEST_DIR) or set GTEST_ROOT=/path/to/googletest." >&2; \
		exit 1; \
	}

$(OBJ_DIR)/gtest-all.o: $(GTEST_SOURCE_SENTINEL) | $(OBJ_DIR)
	@echo "[gtest] Compiling $<"
	@"$(CXX)" $(COMMON_CXXFLAGS) -I"$(GTEST_ROOT_RESOLVED)" -I"$(GTEST_INCLUDE_DIR)" \
		-c "$<" -o "$@"

$(OBJ_DIR)/gtest_main.o: $(GTEST_ROOT_RESOLVED)/src/gtest_main.cc $(GTEST_SOURCE_SENTINEL) | $(OBJ_DIR)
	@echo "[gtest] Compiling $<"
	@"$(CXX)" $(COMMON_CXXFLAGS) -I"$(GTEST_ROOT_RESOLVED)" -I"$(GTEST_INCLUDE_DIR)" \
		-c "$<" -o "$@"

$(GTEST_LIB): $(OBJ_DIR)/gtest-all.o | $(LIB_DIR)
	@echo "[gtest] Archiving $@"
	@"$(AR)" rcs "$@" "$<"

$(GTEST_MAIN_LIB): $(OBJ_DIR)/gtest_main.o | $(LIB_DIR)
	@echo "[gtest] Archiving $@"
	@"$(AR)" rcs "$@" "$<"
endif

$(OBJ_DIR)/%.o: $(UNIT_ROOT)/src/%.c | $(OBJ_DIR)
	@echo "[cc] $<"
	@"$(CC)" $(COMMON_CFLAGS) $(COMMON_INCLUDE_FLAGS) -c "$<" -o "$@"

$(OBJ_DIR)/%.o: $(UNIT_ROOT)/tests/%.cpp | $(OBJ_DIR)
	@echo "[cxx] $<"
	@"$(CXX)" $(COMMON_CXXFLAGS) $(COMMON_INCLUDE_FLAGS) -I"$(GTEST_INCLUDE_DIR)" \
		$(COMMON_DEFINES) -c "$<" -o "$@"

$(TEST_BINARY): $(GTEST_BUILD_DEPS) $(ALL_OBJECTS) | $(BIN_DIR)
	@echo "[link] $@"
	@"$(CXX)" -pthread $(LDLIBS_COVERAGE) \
		$(ALL_OBJECTS) \
		"$(GTEST_MAIN_LIB)" \
		"$(GTEST_LIB)" \
		-o "$@"
	@echo "Built:"
	@echo "  $@"

maybe-run:
ifeq ($(RUN_TESTS),1)
	@echo
	@echo "========================================="
	@echo "Running unit tests..."
	@echo "========================================="
	@"$(TEST_BINARY)" --gtest_color=yes $(TEST_ARGS)
ifeq ($(ENABLE_COVERAGE),1)
	@$(MAKE) coverage-report ENABLE_COVERAGE=1 RUN_TESTS=0 TEST_ARGS="$(TEST_ARGS)"
endif
endif

test: info catalog build
	@echo
	@echo "========================================="
	@echo "Running unit tests..."
	@echo "========================================="
	@"$(TEST_BINARY)" --gtest_color=yes $(TEST_ARGS)

coverage: ENABLE_COVERAGE=1
coverage: clean test coverage-report

coverage-report: build
	@echo
	@echo "========================================="
	@echo "Generating coverage report..."
	@echo "========================================="
	@if command -v gcovr >/dev/null 2>&1; then \
		cd "$(BUILD_DIR)" && \
		gcovr --root "$(SOURCE_ROOT)" \
			--html --html-details \
			--output coverage.html \
			--exclude '.*gtest.*' \
			--exclude '.*unit_test/tests.*' \
			--exclude '.*unit_test/src/host_.*' \
			-v; \
		echo "Coverage report generated: $(BUILD_DIR)/coverage.html"; \
	elif command -v lcov >/dev/null 2>&1; then \
		cd "$(BUILD_DIR)" && \
		lcov --capture \
			--directory . \
			--output-file coverage.info \
			--no-external \
			--exclude '*/gtest/*' \
			--exclude '*/unit_test/tests/*' \
			--exclude '*/unit_test/src/host_*' && \
		genhtml coverage.info --output-directory coverage_html; \
		echo "Coverage report generated: $(BUILD_DIR)/coverage_html/index.html"; \
	else \
		echo "WARNING: gcovr or lcov not found. Installing gcovr for coverage report..."; \
		echo "Run: pip install gcovr  OR  apt-get install gcovr"; \
		echo "Skipping HTML report generation."; \
		cd "$(OBJ_DIR)" && \
		for gcda_file in $$(find . -name "*.gcda" 2>/dev/null); do \
			gcov "$${gcda_file%.gcda}.gcno" 2>/dev/null || true; \
		done; \
		echo "Basic gcov output generated in $(OBJ_DIR)/"; \
	fi

clean:
	@echo "[clean] Removing previous build artifacts from $(BUILD_DIR)"
	@rm -rf "$(BUILD_DIR)"

help:
	@echo "Targets:"
	@echo "  make            Build the unit-test binary"
	@echo "  make test       Build and run tests"
	@echo "  make coverage   Clean, build with coverage, run tests, and generate coverage output"
	@echo "  make clean      Remove build artifacts"
	@echo
	@echo "Variables:"
	@echo "  SOURCE_ROOT=/path/to/userapps"
	@echo "  BUILD_DIR=/path/to/build"
	@echo "  GTEST_DIR=/path/to/local/googletest-clone"
	@echo "  GTEST_ROOT=/path/to/googletest"
	@echo "  RUN_TESTS=1"
	@echo "  ENABLE_COVERAGE=1"
	@echo "  TEST_ARGS='--gtest_filter=Suite.Name'"
