#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "anim_decode.h"

anim_t *mp4_load(UINT8 *data, UINTN size, UINTN tgt_w, UINTN tgt_h);
int anim_advance_n(anim_t *a, UINTN n);
void anim_free(anim_t *a);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    /* Exact-size heap copy so reads past the file end are caught by ASan.
       The loader takes ownership of the buffer (frees it itself on
       every failure path and in anim_free), so it is not freed here. */
    uint8_t *buf = malloc(size ? size : 1);
    if (!buf) return 0;
    if (size) memcpy(buf, data, size);
    anim_t *a = mp4_load(buf, size, 640, 480);
    if (a) {
        anim_advance_n(a, 4);
        anim_free(a);
    }
    return 0;
}
