; =============================================================================
; Seamless Structures - VBox 7.2.6
; Source: include/VBox/VMMDev.h
; =============================================================================

; VMMDevSeamlessChangeRequest (VMMDevReq_GetSeamlessChangeRequest = 73)
; size = 24 (header) + 8 = 32
struct VMMDEV_SEAMLESS_CHANGE_REQUEST
    header      VMMDEV_HEADER
    mode        dd ?    ; OUT: VMMDevSeamlessMode (0=disabled, 1=visible, 2=host_window)
    eventAck    dd ?    ; IN:  VMMDEV_EVENT_SEAMLESS_MODE_CHANGE for ACK
ends

; RTRECT - rectangle (for VideoSetVisibleRegion)
struct RTRECT
    xLeft       dd ?
    yTop        dd ?
    xRight      dd ?
    yBottom     dd ?
ends

; VMMDevVideoSetVisibleRegion (VMMDevReq_VideoSetVisibleRegion = 72)
; Variable length: header(24) + cRect(4) + Rect[cRect] (16 each)
; For KolibriOS - single rectangle (full screen)
struct VMMDEV_VIDEO_SET_VISIBLE_REGION
    header      VMMDEV_HEADER
    cRect       dd ?            ; Number of rectangles
    rect0       RTRECT          ; First (and only) rectangle
ends
