/*
 * Host stand-ins for the firmware side of the config parsers: an in-memory
 * boot.conf (the fuzz input) behind efi_fopen/efi_fread, an allocator-only
 * EFI_BOOT_SERVICES table, and no-op versions of the volume discovery,
 * logging and persistent-state modules (not parsers of untrusted bytes).
 */
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "config_internal.h"
#include "visor_state.h"

const uint8_t *shim_file_data;
size_t shim_file_size;

/* The real efi_helpers.c reaches the firmware through these tables. */
static EFI_STATUS EFIAPI fake_alloc(EFI_MEMORY_TYPE t, UINTN size, VOID **out) {
    (void)t;
    *out = malloc(size ? size : 1);
    return *out ? EFI_SUCCESS : EFI_OUT_OF_RESOURCES;
}
static EFI_STATUS EFIAPI fake_free(VOID *p) { free(p); return EFI_SUCCESS; }

static EFI_STATUS EFIAPI fake_handle_protocol(EFI_HANDLE h, EFI_GUID *g, VOID **i) {
    (void)h; (void)g; (void)i;
    return EFI_UNSUPPORTED;   /* no volumes on the host */
}

static EFI_BOOT_SERVICES fake_bs;
static EFI_SYSTEM_TABLE fake_st;
EFI_BOOT_SERVICES *BS = &fake_bs;
EFI_SYSTEM_TABLE *ST = &fake_st;
EFI_RUNTIME_SERVICES *RT;
EFI_HANDLE IH;
EFI_GUID gEfiLoadedImageProtocolGuid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
EFI_GUID gEfiSimpleFileSystemProtocolGuid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;

__attribute__((constructor)) static void shim_init(void) {
    fake_bs.AllocatePool = fake_alloc;
    fake_bs.FreePool = fake_free;
    fake_bs.HandleProtocol = fake_handle_protocol;
}

int visor_boot_services_active = 1;
UINT64 arch_now_us(void) { return 0; }
void efi_log(CHAR16 *msg) { (void)msg; }
UINTN UnicodeSPrint(CHAR16 *buf, UINTN size, CONST CHAR16 *fmt, ...) {
    (void)fmt;
    if (size >= sizeof(CHAR16)) buf[0] = 0;
    return 0;
}
VOID EFIAPI CopyMem(VOID *dst, VOID *src, UINTN n) { memmove(dst, src, n); }
VOID ZeroMem(VOID *dst, UINTN n) { memset(dst, 0, n); }

/* In-memory file: the fuzz input is the only file that exists. */
static EFI_FILE_PROTOCOL fake_fh;
static efi_file_t fake_file;
static size_t fake_pos;
efi_file_t *efi_fopen(CHAR16 *path) {
    (void)path;
    fake_file.handle = &fake_fh;
    fake_pos = 0;
    return &fake_file;
}
void efi_fclose(efi_file_t *f) { (void)f; }
UINT64 efi_file_size(EFI_FILE_PROTOCOL *fh) { (void)fh; return shim_file_size; }
UINTN efi_fread(efi_file_t *f, void *buf, UINTN size) {
    (void)f;
    size_t left = shim_file_size - fake_pos;
    if (size > left) size = left;
    memcpy(buf, shim_file_data + fake_pos, size);
    fake_pos += size;
    return size;
}

/* Volume discovery, logging to disk, persistent state: no ESP here. */
EFI_FILE_PROTOCOL *efi_open_dir(EFI_FILE_PROTOCOL *r, CHAR16 *p) { (void)r; (void)p; return NULL; }
int efi_read_dirent(EFI_FILE_PROTOCOL *d, CHAR16 *n, UINTN c, int *dir) { (void)d; (void)n; (void)c; (void)dir; return 0; }
int efi_rename_file_on_handle(EFI_HANDLE v, CHAR16 *a, CHAR16 *b) { (void)v; (void)a; (void)b; return 0; }
int efi_log_file_enabled(void) { return 0; }
void efi_log_set_file(int e) { (void)e; }
icon_t *gui_load_icon(CHAR16 *path) { (void)path; return NULL; }
UINT32 visor_state_get_theme(visor_state_storage_t s) { (void)s; return 0; }
EFI_STATUS visor_state_set_theme(visor_state_storage_t s, UINT32 v) { (void)s; (void)v; return EFI_SUCCESS; }
int visor_windows_bootnext;
EFI_STATUS detect_entries(config_t *c) { (void)c; return EFI_SUCCESS; }
void config_exclude_self_entries(config_t *c) { (void)c; }
int entry_takes_default_cmdline(CHAR16 *k, int t) { (void)k; (void)t; return 0; }
int dc_foreign_volume;
UINT32 efi_rand(void) { return 4; }
int efi_handle_matches_partition_uuid(EFI_HANDLE h, CHAR16 *u) { (void)h; (void)u; return 0; }
EFI_FILE_PROTOCOL *root_from_handle(EFI_HANDLE h) { (void)h; return NULL; }
