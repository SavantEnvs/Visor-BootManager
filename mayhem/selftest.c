/* Known-answer tests for the decoders and the boot.conf parser (normal build, no sanitizers).
 * usage: selftest <png> <gif> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config_internal.h"

extern const uint8_t *shim_file_data;
extern size_t shim_file_size;
icon_t *png_load(UINT8 *data, UINTN size);
anim_t *gif_load(UINT8 *data, UINTN size);
int anim_advance_n(anim_t *a, UINTN n);
void anim_free(anim_t *a);

static int passed, failed;
#define CHECK(name, cond) do { if (cond) { passed++; printf("PASS %s\n", name); } \
    else { failed++; printf("FAIL %s\n", name); } } while (0)

static uint8_t *slurp(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "cannot open %s\n", path); exit(2); }
    fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *b = malloc(*n ? *n : 1);
    if (fread(b, 1, *n, f) != *n) exit(2);
    fclose(f);
    return b;
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    size_t n;
    uint8_t *png = slurp(argv[1], &n);
    icon_t *ic = png_load(png, n);
    CHECK("png decodes", ic != NULL);
    if (ic) {
        CHECK("png size 4x4", ic->width == 4 && ic->height == 4);
        CHECK("png pixel (0,0) is 0,0,128", ic->pixels[0] == 0xff000080u);
        CHECK("png pixel (1,1) is 60,60,128", ic->pixels[5] == 0xff3c3c80u);
        CHECK("png pixel (3,2) is 180,120,128", ic->pixels[11] == 0xffb47880u);
    }
    uint8_t *gif = slurp(argv[2], &n);
    anim_t *a = gif_load(gif, n);
    CHECK("gif decodes", a != NULL);
    if (a) {
        anim_advance_n(a, 1);
        CHECK("gif size 2x2", a->width == 2 && a->height == 2);
        CHECK("gif first pixels red,green,green",
              a->canvas[0] == 0xffff0000u && a->canvas[1] == 0xff00ff00u &&
              a->canvas[2] == 0xff00ff00u);
        anim_free(a);
    }
    const char *conf = "# test\ntimeout = 7\n\nentry {\nname = Alpha\nkernel = /vmlinuz\n}\n";
    shim_file_data = (const uint8_t *)conf; shim_file_size = strlen(conf);
    config_t c; memset(&c, 0, sizeof c);
    config_parse(&c);
    CHECK("config timeout=7", c.timeout == 7 && c.timeout_set);
    CHECK("config has one entry", c.entry_count == 1 && c.entries != NULL);
    if (c.entries) {
        CHECK("config entry name", c.entries->name && efi_strcmp(c.entries->name, L"Alpha") == 0);
        CHECK("config entry kernel path", c.entries->kernel_path &&
              efi_strcmp(c.entries->kernel_path, L"\\vmlinuz") == 0);
    }
    config_free(&c);
    printf("SUMMARY passed=%d failed=%d\n", passed, failed);
    return failed != 0;
}
