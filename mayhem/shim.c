/* Host shim for the few gnu-efi / Visor firmware helpers the decoders call. */
#include <stdlib.h>
#include <string.h>
#include <efi.h>
#include <efilib.h>

void *efi_allocate_pool(UINTN size) { return malloc(size ? size : 1); }
void efi_free_pool(void *ptr) { free(ptr); }
void efi_log(CHAR16 *msg) { (void)msg; }

VOID EFIAPI CopyMem(VOID *dst, VOID *src, UINTN n) { memmove(dst, src, n); }
VOID ZeroMem(VOID *dst, UINTN n) { memset(dst, 0, n); }

/* Only used to format log lines that the shim discards. */
UINTN UnicodeSPrint(CHAR16 *buf, UINTN size, CONST CHAR16 *fmt, ...) {
    (void)fmt;
    if (size >= sizeof(CHAR16)) buf[0] = 0;
    return 0;
}
