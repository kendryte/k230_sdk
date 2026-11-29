#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size > (1U << 16)) {
    return 0;
  }

  char *buffer = (char *)malloc(size + 1);
  if (buffer == NULL) {
    return 0;
  }

  memcpy(buffer, data, size);
  buffer[size] = '\0';

  cJSON *root = cJSON_ParseWithLengthOpts(buffer, size, NULL, 0);
  if (root != NULL) {
    char *printed = cJSON_PrintUnformatted(root);
    if (printed != NULL) {
      cJSON_free(printed);
    }

    cJSON *duplicate = cJSON_Duplicate(root, 1);
    if (duplicate != NULL) {
      cJSON_Delete(duplicate);
    }

    cJSON_Delete(root);
  }

  cJSON_Minify(buffer);
  root = cJSON_Parse(buffer);
  if (root != NULL) {
    cJSON_Delete(root);
  }

  free(buffer);
  return 0;
}
