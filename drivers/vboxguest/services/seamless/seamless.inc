; =============================================================================
; Module      : VMMDev Seamless Mode Service
; Purpose     : Receive seamless mode requests from host
; File        : services/seamless/seamless.inc
; Protocol    : VMMDevReq_GetSeamlessChangeRequest (73)
;
; Seamless mode = "seamless windows": guest windows render as host windows,
; without VM frame. Host periodically asks guest: "which screen areas
; are occupied by windows?" (visible region).
;
; For KolibriOS full seamless is not yet possible (no API to get
; window regions), but we:
;   1. Report VMMDEV_GUEST_SUPPORTS_SEAMLESS to host -> the
;      "View -> Seamless Mode" button in VBox GUI becomes active
;   2. Receive SEAMLESS_MODE_CHANGE events via IRQ
;   3. Query current mode via GetSeamlessChangeRequest
;   4. When seamless enabled -> send visible region = full screen
;      (single rectangle 0,0 -> width,height)
;
; Architecture (like display):
;   IRQ event -> seamless_handle_event -> pending=1, timestamp
;   Timer tick -> seamless_tick -> if pending and debounce elapsed -> process
; =============================================================================

svc_seamless_name db "SEAMLESS", 0

; --- Data ---
align 4
vbox_seamless_enabled       dd 0
vbox_seamless_current_mode  dd 0        ; VMMDEV_SEAMLESS_*
vbox_seamless_pending       dd 0
vbox_seamless_event_time    dd 0

; Debounce: 500ms (50 ticks * 10ms)
SEAMLESS_DELAY_TICKS        equ 50

; --- GetSeamlessChangeRequest packet ---
align 4
vmmdev_seamless_change_s VMMDEV_SEAMLESS_CHANGE_REQUEST \
    <sizeof.VMMDEV_SEAMLESS_CHANGE_REQUEST, \
        VMMDEV_REQUEST_HEADER_VERSION, \
        VMMDEV_REQ_GET_SEAMLESS_CHANGE, \
        0, 0, 0>, \
    0, \
    VMMDEV_EVENT_SEAMLESS_MODE_CHANGE   ; eventAck

align 4
seamless_change_virt    dd 0
seamless_change_phys    dd 0

; --- VideoSetVisibleRegion packet (1 rectangle) ---
align 4
vmmdev_visible_region_s VMMDEV_VIDEO_SET_VISIBLE_REGION \
    <sizeof.VMMDEV_VIDEO_SET_VISIBLE_REGION, \
        VMMDEV_REQUEST_HEADER_VERSION, \
        VMMDEV_REQ_VIDEO_SET_VISIBLE_REGION, \
        0, 0, 0>, \
    1, \
    <0, 0, 0, 0>   ; rect0: filled at call time

align 4
visible_region_virt     dd 0
visible_region_phys     dd 0

; seamless_init - Initialize
proc seamless_init uses ebx
    DEBUGF 2, "[VBoxGuest] [Seamless] Initializing...\n"

    ; --- Packet physical addresses ---
    mov eax, vmmdev_seamless_change_s
    mov [seamless_change_virt], eax
    invoke GetPhysAddr
    test eax, eax
    jz .phys_failed
    mov [seamless_change_phys], eax

    mov eax, vmmdev_visible_region_s
    mov [visible_region_virt], eax
    invoke GetPhysAddr
    test eax, eax
    jz .phys_failed
    mov [visible_region_phys], eax

    DEBUGF __DEBUG_SEAMLESS__, "[VBoxGuest] [Seamless] SeamlessChange pkt: virt=0x%x phys=0x%x\n", \
        [seamless_change_virt], [seamless_change_phys]
    DEBUGF __DEBUG_SEAMLESS__, "[VBoxGuest] [Seamless] VisibleRegion pkt:  virt=0x%x phys=0x%x\n", \
        [visible_region_virt], [visible_region_phys]

    mov dword [vbox_seamless_enabled], 1
    mov dword [vbox_seamless_current_mode], VMMDEV_SEAMLESS_DISABLED

    ; Query current mode immediately (might already be enabled)
    call seamless_query_mode

    DEBUGF 2, "[VBoxGuest] [Seamless] Initialized OK (mode=%d)\n", \
        [vbox_seamless_current_mode]
    xor eax, eax
    ret

.phys_failed:
    DEBUGF 2, "[VBoxGuest] [Seamless] GetPhysAddr failed\n"
    mov eax, VERR_GENERAL_FAILURE
    ret
endp

; seamless_handle_event - From IRQ context
proc seamless_handle_event
    test eax, VMMDEV_EVENT_SEAMLESS_MODE_CHANGE
    jz .done
    cmp dword [vbox_seamless_enabled], 0
    je .done

    invoke GetTimerTicks
    mov [vbox_seamless_event_time], eax
    mov dword [vbox_seamless_pending], 1

    DEBUGF __DEBUG_SEAMLESS__, "[VBoxGuest] [Seamless] Event queued\n"
.done:
    ret
endp

; seamless_tick - From timer, debounce
proc seamless_tick
    cmp dword [vbox_seamless_pending], 0
    je .done

    invoke GetTimerTicks
    sub eax, [vbox_seamless_event_time]
    cmp eax, SEAMLESS_DELAY_TICKS
    jb .done

    mov dword [vbox_seamless_pending], 0

    DEBUGF __DEBUG_SEAMLESS__, "[VBoxGuest] [Seamless] Processing mode change...\n"
    call seamless_query_mode

.done:
    ret
endp

; seamless_query_mode - Query current seamless mode from host (req 73)
proc seamless_query_mode uses ebx edi
    mov edi, [seamless_change_virt]
    test edi, edi
    jz .bad_ptr

    ; Fill request
    mov dword [edi + VMMDEV_SEAMLESS_CHANGE_REQUEST.header.rc], 0
    mov dword [edi + VMMDEV_SEAMLESS_CHANGE_REQUEST.mode], 0
    mov dword [edi + VMMDEV_SEAMLESS_CHANGE_REQUEST.eventAck], \
        VMMDEV_EVENT_SEAMLESS_MODE_CHANGE

    ; Send
    stdcall vmmdev_send_request, [seamless_change_phys]

    ; Check rc
    mov eax, [edi + VMMDEV_SEAMLESS_CHANGE_REQUEST.header.rc]
    test eax, eax
    jnz .error

    ; Read mode
    mov eax, [edi + VMMDEV_SEAMLESS_CHANGE_REQUEST.mode]
    mov ebx, [vbox_seamless_current_mode]
    mov [vbox_seamless_current_mode], eax

    DEBUGF 2, "[VBoxGuest] [Seamless] Mode: %d -> %d\n", ebx, eax

    ; Handle mode change
    cmp eax, VMMDEV_SEAMLESS_DISABLED
    je .mode_disabled

    cmp eax, VMMDEV_SEAMLESS_VISIBLE_REGION
    je .mode_visible_region

    cmp eax, VMMDEV_SEAMLESS_HOST_WINDOW
    je .mode_host_window

    DEBUGF 2, "[VBoxGuest] [Seamless] Unknown mode: %d\n", eax
    ret

.mode_disabled:
    DEBUGF 2, "[VBoxGuest] [Seamless] Seamless DISABLED\n"
    ret

.mode_visible_region:
    DEBUGF 2, "[VBoxGuest] [Seamless] Seamless ENABLED (visible region)\n"
    ; Send visible area = full screen
    call seamless_send_fullscreen_region
    ret

.mode_host_window:
    DEBUGF 2, "[VBoxGuest] [Seamless] Seamless ENABLED (host window)\n"
    call seamless_send_fullscreen_region
    ret

.bad_ptr:
    DEBUGF 2, "[VBoxGuest] [Seamless] Bad pointer\n"
    ret

.error:
    DEBUGF 2, "[VBoxGuest] [Seamless] GetSeamlessChange failed: rc=0x%x\n", eax
    ret
endp

; seamless_send_fullscreen_region - Send visible region = full screen
proc seamless_send_fullscreen_region uses ebx edi
    mov edi, [visible_region_virt]
    test edi, edi
    jz .bad_ptr

    ; Get current resolution from KOS
    invoke GetDisplay
    test eax, eax
    jz .no_display

    mov ebx, eax
    mov ecx, [ebx + DISPLAY.width]
    mov edx, [ebx + DISPLAY.height]

    DEBUGF 1, "[VBoxGuest] [Seamless] Sending region: 0,0 -> %d,%d\n", ecx, edx

    ; Fill header
    mov dword [edi + VMMDEV_VIDEO_SET_VISIBLE_REGION.header.rc], 0

    ; Fill rectangle
    mov dword [edi + VMMDEV_VIDEO_SET_VISIBLE_REGION.cRect], 1
    mov dword [edi + VMMDEV_VIDEO_SET_VISIBLE_REGION.rect0.xLeft],   0
    mov dword [edi + VMMDEV_VIDEO_SET_VISIBLE_REGION.rect0.yTop],    0
    mov       [edi + VMMDEV_VIDEO_SET_VISIBLE_REGION.rect0.xRight],  ecx
    mov       [edi + VMMDEV_VIDEO_SET_VISIBLE_REGION.rect0.yBottom], edx

    ; Send
    stdcall vmmdev_send_request, [visible_region_phys]

    mov eax, [edi + VMMDEV_VIDEO_SET_VISIBLE_REGION.header.rc]
    test eax, eax
    jnz .error

    DEBUGF 1, "[VBoxGuest] [Seamless] Region sent OK\n"
    xor eax, eax
    ret

.bad_ptr:
    DEBUGF 2, "[VBoxGuest] [Seamless] Bad pointer\n"
    ret
.no_display:
    DEBUGF 2, "[VBoxGuest] [Seamless] No display\n"
    ret
.error:
    DEBUGF 2, "[VBoxGuest] [Seamless] SetVisibleRegion failed: rc=0x%x\n", eax
    ret
endp

; seamless_disable - Disable seamless
proc seamless_disable
    DEBUGF 2, "[VBoxGuest] [Seamless] Disabling...\n"
    mov dword [vbox_seamless_enabled], 0
    mov dword [vbox_seamless_pending], 0
    mov dword [vbox_seamless_current_mode], VMMDEV_SEAMLESS_DISABLED
    xor eax, eax
    ret
endp

REGISTER_SERVICE svc_seamless_name, SEAMLESS_EVENT_MASK, VMMDEV_GUEST_SUPPORTS_SEAMLESS, \
    seamless_init, 0, seamless_disable, seamless_handle_event, seamless_tick, AUTOSTART_SEAMLESS
