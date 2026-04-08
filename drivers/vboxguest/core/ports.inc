; =============================================================================
; Module      : VMMDev I/O Ports
; Purpose     : VMMDev I/O port operations (fast request/events)
; File        : core/ports.inc
; =============================================================================

; -----------------------------------------------------------------------------
; vmmdev_send_request - send physical address of VMMDev request to I/O port
;
; Input : phys_addr - physical address of VMMDev packet
; Output: -
; -----------------------------------------------------------------------------
proc vmmdev_send_request uses edx, phys_addr:dword
    mov eax, [phys_addr]

    mov dx,  [vbox_device.port]
    out dx,  eax

    ; Spin-wait (~1ms): gives the host time to process the request
    mov ecx, 1000000
.wait:
	xor eax, eax
	loop .wait

    ret
endp

; -----------------------------------------------------------------------------
; ports_init - verify that port is set
;
; Output: eax = 0 success / VERR_INVALID_PARAMETER
; -----------------------------------------------------------------------------
proc ports_init
    movzx eax, word [vbox_device.port]
    test eax, eax
    jz .bad
    xor eax, eax
    ret
.bad:
    mov eax, VERR_INVALID_PARAMETER
    ret
endp


