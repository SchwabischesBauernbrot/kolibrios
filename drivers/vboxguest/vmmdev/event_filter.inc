; =============================================================================
; Модуль      : VMMDev Event Filter
; Назначение  : Фильтр событий VMMDev (REQ 42)
; Файл        : vmmdev/event_filter.inc
; =============================================================================

; vmmdev_update_event_filter - Обновить фильтр по маске из dispatcher
proc vmmdev_update_event_filter
    mov edi, [vbox_device.filter_virt]
    test edi, edi
    jz .bad

    ; Обновить or_mask в пакете
    mov [edi + VMMDEV_CTL_GUEST_FILTER_MASK.or_mask], eax
    mov dword [edi + VMMDEV_CTL_GUEST_FILTER_MASK.header.rc], 0

    DEBUGF 2, "[VBoxGuest] [Filter] Updating event filter: or_mask=0x%x\n", eax

    mov ebx, [vbox_device.filter_phys]
    stdcall vmmdev_send_request, ebx

    mov eax, [edi + VMMDEV_CTL_GUEST_FILTER_MASK.header.rc]
    ret

.bad:
    mov eax, VERR_INVALID_POINTER
    ret
endp