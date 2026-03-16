;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                              ;;
;; Copyright (C) KolibriOS team 2004-2015. All rights reserved. ;;
;; Distributed under terms of the GNU General Public License    ;;
;;                                                              ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


format PE DLL native 0.05
entry START

DEBUG        equ 1
__DEBUG__    equ 1
__DEBUG_LEVEL__ equ 1

API_VERSION     equ 0  ;debug

STRIDE       equ 4      ;size of row in devices table

SRV_GETVERSION  equ 0

VirtVendorID1   equ 0x1af4
VirtVendorID2   equ 0x1b36

section '.flat' code readable writable executable
include '../proc32.inc'
include '../struct.inc'
include '../macros.inc'
include '../peimport.inc'
include '../fdo.inc'

proc START c, state:dword, cmdline:dword

        cmp     [state], 1
        jne     .exit
.entry:
        push    esi
        mov     esi, msgInit
        invoke  SysMsgBoardStr

        call    detect
        pop     esi
        invoke  RegService, my_service, service_proc
.exit:
        mov     eax, 1
        ret
endp

proc detect 
        push    ebx
        invoke  GetPCIList

        test    eax, eax
        jz      .finish

        mov     ebx, eax
.next_dev:
        mov     eax, [eax+PCIDEV.fd]

        test    eax, eax
        jz      .finish

        cmp     eax, ebx
        jz      .finish

        mov     edx, [eax+PCIDEV.vendor_device_id]
        test    edx, edx
        jz      .null_entry

        cmp     dx, VirtVendorID1
        je      .isVirt

        cmp     dx, VirtVendorID2
        je      .isVirt

        mov     esi, msgNVirtIO
        jmp     @F

.isVirt:
        mov     esi, msgVirtIO
@@:

        DEBUGF  1, "I: %s %x\n", esi, edx

        jmp     .next_dev

.null_entry:
        mov     esi, msgDetNull
        invoke  SysMsgBoardStr

.finish:
        xor eax, eax
        pop ebx
        inc eax
        ret
endp

proc service_proc stdcall, ioctl:dword
        mov     ebx, [ioctl]
        mov     eax, [ebx+IOCTL.io_code]
        cmp     eax, SRV_GETVERSION
        jne     @F

        mov     eax, [ebx+IOCTL.output]
        cmp     [ebx+IOCTL.out_size], 4
        jne     .fail
        mov     dword [eax], API_VERSION
        xor     eax, eax
        ret
@@:
.fail:
        or      eax, -1
        ret
endp

align 4

my_service   db 'YV_SERVICE',0  ;max 16 chars include zero

msgInit      db 'I: detect PCI hardware............',13,10,0
msgFail      db 'I: device not found',13,10,0
msgDetNull   db 'I: found a null vendor device id',13,10,0
msgVirtIO    db 'VirtIO device',0
msgNVirtIO   db 'Non VirtIO device',0

align 4
data fixups
end data

include_debug_strings