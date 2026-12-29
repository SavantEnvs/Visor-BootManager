#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "config_internal.h"

/* boot.conf bytes for the in-memory file system in shim_fs.c. */
extern const uint8_t *shim_file_data;
extern size_t shim_file_size;

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    uint8_t *buf = malloc(size ? size : 1);
    if (!buf) return 0;
    if (size) memcpy(buf, data, size);
    shim_file_data = buf;
    shim_file_size = size;

    config_t config;
    memset(&config, 0, sizeof(config));
    config_parse(&config);
    config_free(&config);

    free(buf);
    return 0;
}
