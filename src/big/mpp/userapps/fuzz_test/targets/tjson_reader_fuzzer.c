#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "common_tracer.h"
#include "json_reader.h"
#include "json_value.h"
#include "json_writer.h"

int LLVMFuzzerInitialize(int *argc, char ***argv) {
  (void)argc;
  (void)argv;

  if (TCommonTracerHandle == 0) {
    FILE *tracer = fopen("/dev/null", "w");
    TCommonTracerOpenParam_t open_param = {
        .pTracer = tracer ? tracer : stderr,
        .isColor = false,
    };

    (void)TCommonTracer_open(&open_param, &TCommonTracerHandle);
  }

  return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  TJsonReaderHandle_t reader = 0;
  TJsonWriterHandle_t writer = 0;
  TJsonValue_t *root = NULL;
  char *text = NULL;
  TJsonWriterOpenParam_t writer_open_param = {
      .decimals = 6,
      .elementNumberPerLine = 8,
      .indent = "  ",
  };

  if (size == 0 || size > (1U << 16)) {
    return 0;
  }

  if (TJsonReader_open(&reader) != RET_SUCCESS) {
    return 0;
  }

  if (TJsonReader_parse(reader, (const char *)data, (const char *)data + size,
                        &root) == RET_SUCCESS &&
      root != NULL) {
    (void)TJsonValue_size(root);
    (void)TJsonValue_isEmpty(root);

    if (root->type == TJsonValueType_Array && TJsonValue_size(root) > 0) {
      TJsonValue_t *item0 = TJsonValue_item(root, 0);

      if (item0 != NULL) {
        switch (item0->type) {
        case TJsonValueType_Boolean:
          (void)TJsonValue_itemAsBoolean(root, 0);
          break;

        case TJsonValueType_Float:
          (void)TJsonValue_itemAsFloat(root, 0);
          break;

        case TJsonValueType_Integer:
          (void)TJsonValue_itemAsInteger(root, 0);
          break;

        case TJsonValueType_String:
          (void)TJsonValue_itemAsString(root, 0);
          break;

        default:
          break;
        }
      }
    }

    if (root->type == TJsonValueType_Object) {
      (void)TJsonValue_member(root, "key");
    }

    if (TJsonWriter_open(&writer_open_param, &writer) == RET_SUCCESS) {
      if (TJsonWriter_stringify(writer, root, &text) == RET_SUCCESS) {
        free(text);
        text = NULL;
      }
      TJsonWriter_close(&writer);
    }
  }

  if (root != NULL) {
    TJsonValue_delete(&root);
  }

  TJsonReader_close(&reader);
  return 0;
}
