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

section '.flat' code readable writable executable
include '../proc32.inc'
include '../struct.inc'
include '../macros.inc'
include '../peimport.inc'
include '../fdo.inc'
include 'device_table.inc'

proc START c, state:dword, cmdline:dword

        cmp     [state], 1
        jne     .exit
.entry:
        push    esi
        mov     esi, msgInit
        invoke  SysMsgBoardStr

        call    detect
        pop     esi
.exit:
        mov     eax, 1
        ret
endp

proc detect 
        push    ebx
        invoke  GetPCIList

        mov     ebx, eax
.next_dev:
        mov     eax, [eax+PCIDEV.fd]

        cmp     eax, ebx
        jz      .finish
                
        mov     esi, msgVirtIO

        mov     edx, [eax+PCIDEV.vendor_device_id]

        mov     ecx, edx
        shr     ecx, 16         ;cx upper half - device id, dx lower half - vendor id

;prepare regs for find dev proc
        movzx   ecx, cx    
        movzx   edx, dx     

        push    eax

        stdcall PCI_find_dev, edx, ecx
        test    eax, eax
        jz     .notVirt

        add     eax, 4
        DEBUGF  1, "I: %s %x:%x -> %s\n", esi, dx, cx, [eax]

.notVirt:
        pop     eax
        jmp     .next_dev

.finish:
        xor eax, eax
        pop ebx
        inc eax
        ret
endp

align 4

msgInit      db 'I: detecting VirtIO drivers',13,10,0
msgVirtIO    db 'VirtIO driver',0

align 4
data fixups
end data

include_debug_strings