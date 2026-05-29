; =============================================================================
; Module      : VBox Shared Clipboard Service
; File        : services/clipboard/clipboard.inc
;
; Architecture: Async state machine + IOCTL ABI
;   clipboard_init   - HGCM connect + listener packet allocation
;   clipboard_enable - send first MSG_OLD_GET_WAIT (async)
;   clipboard_on_tick - check async request completion + resubmit
;
; Host and guest data transferred via IOCTL (application):
;   CLIP_STATUS (10) - status (formats, host_new)
;   CLIP_READ   (11) - read host data (HGCM DATA_READ)
;   CLIP_WRITE  (12) - write guest data (buffering + HGCM REPORT_FORMATS)
;
; Protocol source: VBox 7.2.6
;   include/VBox/HostServices/VBoxClipboardSvc.h
; =============================================================================

svc_clipboard_name db "CLIPBOARD", 0

align 4
sz_clipboard_hgcm_service db 'VBoxSharedClipboard', 0

align 4
clip_state CLIPBOARD_STATE

; clipboard_init - Connect to HGCM + allocate listener packet
proc clipboard_init uses ebx
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Initializing...\n"

    mov eax, [vbox_device.hgcm_connect_virt]
    test eax, eax
    jz .hgcm_not_ready

    cmp dword [clip_state.connected], 1
    je .already_connected

    ; --- Connect to HGCM ---
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Connecting to '%s'...\n", sz_clipboard_hgcm_service
    stdcall hgcm_connect, sz_clipboard_hgcm_service
    test eax, eax
    jz .connect_failed

    mov [clip_state.client_id], eax
    mov dword [clip_state.connected], 1
    mov dword [clip_state.listen_state], CLIP_LISTEN_IDLE
    mov dword [clip_state.error_count], 0
    mov dword [clip_state.formats_host], 0
    mov dword [clip_state.formats_guest], 0
    mov dword [clip_state.has_data], 0
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Connected, client_id=%d\n", eax

    ; --- Allocate listener packet (or reuse existing) ---
    ; On fire-and-forget disconnect, packet is not freed (host may
    ; still DMA-write DONE flag), so we reuse on re-enable.
    cmp dword [clip_state.listen_pkt_virt], 0
    jne .pkt_ready

    invoke KernelAlloc, PAGE_SIZE
    test eax, eax
    jz .alloc_failed

    mov [clip_state.listen_pkt_virt], eax
    invoke GetPhysAddr
    mov [clip_state.listen_pkt_phys], eax
.pkt_ready:

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Listener pkt: virt=0x%x, phys=0x%x\n", \
        [clip_state.listen_pkt_virt], [clip_state.listen_pkt_phys]

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Initialized OK\n"
    xor eax, eax
    ret

.alloc_failed:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] KernelAlloc failed for listener pkt\n"
    stdcall hgcm_disconnect, [clip_state.client_id]
    mov dword [clip_state.connected], 0
    mov eax, VERR_NO_MEMORY
    ret

.connect_failed:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] HGCM connect failed\n"
    mov eax, VERR_HGCM_SERVICE_NOT_FOUND
    ret
.hgcm_not_ready:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] HGCM not ready\n"
    mov eax, VERR_NOT_READY
    ret
.already_connected:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Already connected\n"
    xor eax, eax
    ret
endp

; clipboard_enable - Send first MSG_OLD_GET_WAIT
proc clipboard_enable
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Enabling (async listener)...\n"

    cmp dword [clip_state.connected], 0
    jne .connected

    ; After disable HGCM is disconnected - reconnect
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Not connected, re-initializing...\n"
    call clipboard_init
    test eax, eax
    jnz .init_failed

.connected:
    ; Send first listener request
    call clipboard_listener_submit
    test eax, eax
    jnz .submit_failed

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Enabled OK\n"
    xor eax, eax
    ret

.init_failed:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Enable: re-init failed (0x%x)\n", eax
    ret

.submit_failed:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Enable: first submit failed (0x%x)\n", eax
    xor eax, eax
    ret
endp

; clipboard_on_event - Called from IRQ (dispatcher_dispatch)
; NOTE: IRQ handling is fully delegated to on_tick,
; so we just return here (event already handled in tick)
proc clipboard_on_event
    xor eax, eax
    ret
endp

; clipboard_on_tick - Called from timer
proc clipboard_on_tick
    cmp dword [clip_state.connected], 0
    je .done

    cmp dword [clip_state.error_count], CLIP_MAX_ERRORS
    jae .done

    mov eax, [clip_state.listen_state]

    cmp eax, CLIP_LISTEN_SUBMITTED
    je .check

    ; IDLE - send new request
    call clipboard_listener_submit
    jmp .done

.check:
    call clipboard_listener_check

.done:
    ret
endp

; clipboard_disable - Stop listener, disconnect HGCM
proc clipboard_disable uses edi
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Disabling...\n"

    cmp dword [clip_state.connected], 0
    je .done

    ; If listener pending - fire-and-forget disconnect (no busy-wait).
    ; During shutdown VBox cannot quickly process disconnect due to pending
    ; MSG_OLD_GET_WAIT, and hgcm_send_request hangs in hgcm_wait_async
    ; for ~30-60 sec (HGCM_TIMEOUT_MS = 500000 busy-loop iterations).
    cmp dword [clip_state.listen_state], CLIP_LISTEN_SUBMITTED
    je .fast_disconnect

    ; No pending request - normal disconnect (sync, fast)
    stdcall hgcm_disconnect, [clip_state.client_id]
    jmp .cleanup

.fast_disconnect:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Listener pending - fire-and-forget disconnect\n"

    mov edi, [vbox_device.hgcm_disconnect_virt]
    test edi, edi
    jz .cleanup

    hgcm_prepare_header edi, sizeof.HGCM_DISCONNECT, VMMDEV_HGCM_DISCONNECT
    mov eax, [clip_state.client_id]
    mov [edi + HGCM_DISCONNECT.client_id], eax

    ; Send via VMMDev directly (non-blocking out dx, eax)
    ; Do NOT call hgcm_send_request to avoid hgcm_wait_async
    stdcall vmmdev_send_request, [vbox_device.hgcm_disconnect_phys]

.cleanup:
    ; Do NOT free listener packet - host may still DMA-write DONE flag
    ; to this page. Packet will be reused on next enable.

    ; Free guest->host data buffer
    cmp dword [clip_guest_buf_ptr], 0
    je .no_guest_buf
    invoke KernelFree, [clip_guest_buf_ptr]
    mov dword [clip_guest_buf_ptr], 0
    mov dword [clip_guest_buf_size], 0
.no_guest_buf:

    mov dword [clip_state.connected], 0
    mov dword [clip_state.client_id], 0
    mov dword [clip_state.listen_state], CLIP_LISTEN_IDLE
    mov dword [clip_host_new], 0

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Disabled\n"
.done:
    xor eax, eax
    ret
endp

include 'clipboard_listener.inc'

REGISTER_SERVICE svc_clipboard_name, CLIPBOARD_EVENT_MASK, CLIPBOARD_CAPS_MASK, \
    clipboard_init, clipboard_enable, clipboard_disable, clipboard_on_event, clipboard_on_tick, AUTOSTART_CLIPBOARD
