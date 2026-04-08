; =============================================================================
; Module      : VMMDev Guest Capabilities
; Purpose     : Guest capabilities setup (REQ 56)
; File        : vmmdev/capabilities.inc
; =============================================================================

; vmmdev_update_capabilities - Update caps using runtime mask from dispatcher
proc vmmdev_update_capabilities
    mov edi, [vbox_device.caps_virt]
    test edi, edi
    jz .bad

    ; Update or_mask in packet
    mov [edi + VMMDEV_SET_GUEST_CAPABILITIES2.or_mask], eax
    mov dword [edi + VMMDEV_SET_GUEST_CAPABILITIES2.header.rc], 0

    DEBUGF 2, "[VBoxGuest] [Caps]   Updating capabilities: or_mask=0x%x\n", eax

    mov ebx, [vbox_device.caps_phys]
    stdcall vmmdev_send_request, ebx

    mov eax, [edi + VMMDEV_SET_GUEST_CAPABILITIES2.header.rc]
    ret
.bad:
    mov eax, VERR_INVALID_POINTER
    ret
endp