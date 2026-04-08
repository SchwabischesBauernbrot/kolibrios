; =============================================================================
; Clipboard Constants - from VBox 7.2.6 sources
;
; Sources:
;   include/VBox/HostServices/VBoxClipboardSvc.h
;   include/VBox/GuestHost/SharedClipboard.h
; =============================================================================

; =============================================================================
; Guest function numbers (VBOX_SHCL_GUEST_FN_*)
; Guest calls these functions via HGCM
; =============================================================================
VBOX_SHCL_GUEST_FN_MSG_OLD_GET_WAIT equ 1   ; Wait for host message (blocking, deprecated but works)
VBOX_SHCL_GUEST_FN_REPORT_FORMATS   equ 2   ; Report available formats to host
VBOX_SHCL_GUEST_FN_DATA_READ        equ 3   ; Read data from host
VBOX_SHCL_GUEST_FN_DATA_WRITE       equ 4   ; Write data to host
VBOX_SHCL_GUEST_FN_CONNECT          equ 5   ; (deprecated in 7.x)
VBOX_SHCL_GUEST_FN_REPORT_FEATURES  equ 6   ; Report supported features
VBOX_SHCL_GUEST_FN_QUERY_FEATURES   equ 7   ; Query host features
VBOX_SHCL_GUEST_FN_MSG_PEEK_NOWAIT  equ 8   ; Peek without blocking
VBOX_SHCL_GUEST_FN_MSG_PEEK_WAIT    equ 9   ; Peek with blocking
VBOX_SHCL_GUEST_FN_MSG_GET          equ 10  ; Get message (new protocol)
VBOX_SHCL_GUEST_FN_MSG_CANCEL       equ 26  ; Cancel wait

; Parameter counts
VBOX_SHCL_CPARMS_MSG_OLD_GET_WAIT   equ 2
VBOX_SHCL_CPARMS_REPORT_FORMATS     equ 1
VBOX_SHCL_CPARMS_DATA_READ          equ 3
VBOX_SHCL_CPARMS_DATA_WRITE_OLD     equ 2   ; Without CONTEXT_ID (old protocol)
VBOX_SHCL_CPARMS_DATA_WRITE         equ 3   ; With CONTEXT_ID (new protocol)

; =============================================================================
; Host message types (VBOX_SHCL_HOST_MSG_*)
; Received in parm[0] from MSG_OLD_GET_WAIT
; =============================================================================
VBOX_SHCL_HOST_MSG_QUIT             equ 1   ; Host closes clipboard
VBOX_SHCL_HOST_MSG_READ_DATA        equ 2   ; Host wants to read guest data
VBOX_SHCL_HOST_MSG_FORMATS_REPORT   equ 3   ; Host reports new formats
VBOX_SHCL_HOST_MSG_CANCELED         equ 4   ; Canceled

; =============================================================================
; Format flags (VBOX_SHCL_FMT_*) - BIT MASKS
; =============================================================================
VBOX_SHCL_FMT_NONE                  equ 0x0000
VBOX_SHCL_FMT_UNICODETEXT           equ 0x0001  ; bit 0 - UTF-16LE text
VBOX_SHCL_FMT_BITMAP                equ 0x0002  ; bit 1 - DIB bitmap
VBOX_SHCL_FMT_HTML                  equ 0x0004  ; bit 2 - HTML
VBOX_SHCL_FMT_URI_LIST              equ 0x0008  ; bit 3 - URI list (drag-n-drop)
VBOX_SHCL_FMT_VALID_MASK            equ 0x000F

; Buffer
VBOX_SHCL_MAX_CHUNK_SIZE             equ 0x10000  ; 64KB

; VMMDev event for clipboard
CLIPBOARD_EVENT_MASK                equ VMMDEV_EVENT_HGCM           ; bit 1 = 0x02
CLIPBOARD_CAPS_MASK                 equ 0 ; VMMDEV_GUEST_SUPPORTS_SHCL  ; bit 7 = 0x80

; =============================================================================
; Listener states
; =============================================================================
CLIP_LISTEN_IDLE      equ 0    ; Not listening
CLIP_LISTEN_SUBMITTED equ 1    ; Request sent to VMMDev, waiting for response

; Maximum consecutive errors before disabling
CLIP_MAX_ERRORS       equ 5

; KolibriOS event flags (for CreateEvent)
CLIP_MANUAL_DESTROY   equ 0x80000000  ; Event is not destroyed after WaitEvent

; VBOXGUEST_GUEST_CAPS_OR_MASK equ ( VBOXGUEST_GUEST_CAPS_OR_MASK or CLIPBOARD_CAPS_MASK )
; VBOXGUEST_EVENTS_OR_MASK     equ ( VBOXGUEST_EVENTS_OR_MASK     or CLIPBOARD_EVENT_MASK )