#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <efi.h>
#include <efilib.h>
#include "gui.h"
#include "efi_helpers.h"

icon_t *png_load(UINT8 *data, UINTN size);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    /* Exact-size heap copy so reads past the file end are caught by ASan. */
    uint8_t *buf = malloc(size ? size : 1);
    if (!buf) return 0;
    if (size) memcpy(buf, data, size);
    icon_t *icon = png_load(buf, size);
    if (icon) {
        efi_free_pool(icon->pixels);
        efi_free_pool(icon->scaled);
        efi_free_pool(icon);
    }
    free(buf);
    return 0;
}
