; =============================================================================
; Module      : VMMDev Core
; Purpose     : Basic VMMDev operations: send_request, protocol init
; File        : vmmdev/core.inc
; =============================================================================

; Basic VMMDev protocol setup
proc vmmdev_init_protocol

    ; GuestInfo
    call guest_info_report
    test eax, eax
    jnz .fail

    ; GuestInfo2 (non-fatal - not all VBox versions support it)
    call guest_info_2_report
    test eax, eax
    jz @f
    DEBUGF 2, "[VBoxGuest] [VMMDev] GuestInfo2 failed (rc=0x%x), continuing...\n", eax
@@:

    xor eax, eax
.fail:
    ret
endp
