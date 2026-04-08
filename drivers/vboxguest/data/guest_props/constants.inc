; =============================================================================
; Module      : Guest Properties Constants
; File        : data/guest_props/constants.inc
; Purpose     : HGCM service "VBoxGuestPropSvc" functions and constants
; =============================================================================

; HGCM function numbers (guest side)
GUEST_PROP_FN_GET_PROP          equ 1   ; Get property
GUEST_PROP_FN_SET_PROP          equ 2   ; Set property (with flags)
GUEST_PROP_FN_DEL_PROP          equ 4 ; ?? 3   ; Delete property
GUEST_PROP_FN_SET_PROP_VALUE    equ 3 ; ?? 4   ; Set value (without flags)
GUEST_PROP_FN_ENUM_PROPS        equ 5   ; Enumerate properties
GUEST_PROP_FN_GET_NOTIFICATION  equ 6   ; Wait for change notification

; GUEST_PROP_FN_HOST_SET_PROP_VALUE equ 4 ; not available to guest

; Maximum sizes
GUEST_PROP_MAX_NAME_LEN         equ 256
GUEST_PROP_MAX_VALUE_LEN        equ 1024
GUEST_PROP_MAX_FLAGS_LEN        equ 128
GUEST_PROP_ENUM_BUF_SIZE        equ 4096

; HGCM parameter count for different operations
GUEST_PROP_GET_PARM_COUNT       equ 4   ; name, value, timestamp, flags
GUEST_PROP_SET_PARM_COUNT       equ 3   ; name, value, flags
GUEST_PROP_SET_VALUE_PARM_COUNT equ 2   ; name, value
GUEST_PROP_DEL_PARM_COUNT       equ 1   ; name
GUEST_PROP_ENUM_PARM_COUNT      equ 3   ; patterns, buffer, size

; Standard properties to set during initialization
; /VirtualBox/GuestInfo/OS/Product      = "KolibriOS"
; /VirtualBox/GuestInfo/OS/Release      = "1.0"
; /VirtualBox/GuestAdd/VersionExt       = "1.0.0"
; /VirtualBox/GuestAdd/Revision         = "1"

; Event mask: Guest Properties do not use VMMDev events directly
GUEST_PROP_EVENT_MASK           equ 0
; Capabilities: does not require separate guest caps
GUEST_PROP_CAPS_MASK            equ 0
