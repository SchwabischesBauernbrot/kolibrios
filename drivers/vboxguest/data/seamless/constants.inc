; =============================================================================
; Seamless Constants - VBox 7.2.6
; Source: include/VBox/VMMDevCoreTypes.h, include/VBox/VMMDev.h
; =============================================================================

; VMMDevReq_GetSeamlessChangeRequest
VMMDEV_REQ_GET_SEAMLESS_CHANGE  equ 73

; VMMDevSeamlessMode enum
VMMDEV_SEAMLESS_DISABLED        equ 0   ; Normal mode, full desktop
VMMDEV_SEAMLESS_VISIBLE_REGION  equ 1   ; Top-level windows only
VMMDEV_SEAMLESS_HOST_WINDOW     equ 2   ; Each guest window = host window

; VMMDevReq_VideoSetVisibleRegion
VMMDEV_REQ_VIDEO_SET_VISIBLE_REGION equ 72

; Event: host requests seamless mode switch
; VMMDEV_EVENT_SEAMLESS_MODE_CHANGE = 0x00000020 (bit 5) - already in core/constants.inc

SEAMLESS_EVENT_MASK             equ VMMDEV_EVENT_SEAMLESS_MODE_CHANGE

; Caps: guest supports seamless
; VMMDEV_GUEST_SUPPORTS_SEAMLESS = 0x00000001 - already in core/constants.inc

; Cumulative mask
VBOXGUEST_EVENTS_OR_MASK equ ( VBOXGUEST_EVENTS_OR_MASK or SEAMLESS_EVENT_MASK )
