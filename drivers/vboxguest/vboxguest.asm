; =============================================================================
; Program    : VirtualBox Guest Driver for KolibriOS
; Module     : Main driver entry
; Purpose    : Full-featured driver
; File       : vboxguest.asm
; Author     : lex_coder(lex_coder@mail.ru), Alexey Mikhaylov
;              With moral support from the KolibriOS community
;
; cp /usbhd0/1/kolibrios/drivers/vboxguest/vboxguest /sys/Drivers/vboxguest.sys
; loaddrv vboxguest
;
; =============================================================================
format PE DLL native 0.05
entry START

section '.flat' code readable writable executable

include '../proc32.inc'
include '../struct.inc'
include '../macros.inc'
include '../peimport.inc'
include '../fdo.inc'
include '../pci.inc'

include 'config.inc'
include 'common/common.inc'
include 'data/data.inc'
include 'core/core.inc'
include 'vmmdev/vmmdev.inc'
include 'hgcm/core.inc'
include 'sys/init.inc'
include 'sys/shutdown.inc'
include 'sys/ioctl.inc'
include 'services/services.inc'

BUILD_SERVICE_TABLE

; =============================================================================
; Driver Entry Point
; =============================================================================
proc START c, state:dword, cmdline:dword
    push ebx esi edi
    cmp [state], DRV_ENTRY
    je .entry
    cmp [state], DRV_EXIT
    je .exit

    pop edi esi ebx
    xor eax, eax
    ret

.entry:
    DEBUGF 2, "[VBoxGuest] VBoxGuest Driver v2.0\n"

    call sys_init     ;
    test eax, eax
    jnz .fail

    ; Register service (IOCTL interface for applications)
    invoke RegService, service_name, service_proc

    DEBUGF 2, "[VBoxGuest] IOCTL service '%s' registered (API v%d)\n", service_name, API_VERSION
    DEBUGF 2, "[VBoxGuest] Initialization complete!\n"
    pop edi esi ebx
    ret

.fail:
    DEBUGF 2, "[VBoxGuest] Initialization FAILED\n"

.exit:
    DEBUGF 2, "[VBoxGuest] DRV_EXIT: Shutting down driver\n"
    call sys_shutdown
    pop edi esi ebx
    xor eax, eax
    ret
endp


; =============================================================================
; Data Section
; =============================================================================
align 4
service_name    db 'VBOXGUEST', 0

align 4
vbox_device VBOX_DEVICE

include_debug_strings

align 4
data fixups
end data
