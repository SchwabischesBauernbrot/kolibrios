; =============================================================================
; Clipboard (HGCM service: Shared Clipboard / SHCL)
; =============================================================================
struct SHCL_MSG_GET
    header              HGCM_CALL
    msg_type            HGCM_PARM
    formats             HGCM_PARM
ends

struct SHCL_FORMATS_REPORT
    header              HGCM_CALL
    formats             HGCM_PARM
ends

struct SHCL_DATA_READ
    header              HGCM_CALL
    format              HGCM_PARM
    buffer              HGCM_PARM
    size                HGCM_PARM
ends

struct SHCL_DATA_WRITE
    header              HGCM_CALL
    format              HGCM_PARM
    buffer              HGCM_PARM
ends



; =============================================================================
; Clipboard Structures
;
; NOTE: Old structures SHCL_MSG_GET, SHCL_FORMATS_REPORT,
; SHCL_DATA_READ, SHCL_DATA_WRITE REMOVED - they are not needed.
;
; New code uses a flat HGCM_PARM array + hgcm_call32_pagelist,
; as in guest_props. Structures with embedded HGCM_CALL header
; were only needed for manual packet construction via
; hgcm_send_request, which is no longer used.
; =============================================================================

; struct CLIPBOARD_STATE
;     client_id           dd ?    ; HGCM client ID
;     connected           dd ?    ; 0 = not connected, 1 = connected
;     formats_host        dd ?    ; Formats available on host (bitmask of VBOX_SHCL_FMT_*)
;     formats_guest       dd ?    ; Formats available on guest
;     listen_state dd ?
;     error_count dd ?
; ends

struct CLIPBOARD_STATE
    client_id       dd ?    ; HGCM client ID
    connected       dd ?    ; 0/1
    listen_state    dd ?    ; IDLE/SUBMITTED
    error_count     dd ?    ; Error counter
    formats_host    dd ?    ; Host formats
    formats_guest   dd ?    ; Our formats
    has_data        dd ?    ; Data available for reading
    data_size       dd ?    ; Data size

    ; Dynamically allocated buffers
    data_buf_ptr    dd ?    ; -> clip_data_buf (KernelAlloc 64K)
    listen_pkt_virt dd ?    ; -> clip_listen_pkt (KernelAlloc 4096, DMA)
    listen_pkt_phys dd ?    ; phys. address of listen_pkt
    parms_ptr       dd ?    ; -> clip_parms (KernelAlloc)
    debug_buf_ptr   dd ?    ; -> clip_debug_buf (KernelAlloc)

    ; Listener thread (thread-based listener)
    hgcm_event      dd ?    ; event handle (from CreateEvent)
    hgcm_event_id   dd ?    ; event euid  (from CreateEvent)
    thread_id       dd ?    ; thread ID (from CreateThread)
    thread_stop     dd ?    ; 1 = ask thread to stop
ends