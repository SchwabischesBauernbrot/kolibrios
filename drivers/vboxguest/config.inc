; =============================================================================
; Module      : Config
; Purpose     : VBoxGuest Configuration
; File        : config.inc
; =============================================================================

; =============================================================================
; Service autostart
; =============================================================================
AUTOSTART_MOUSE           = 1      ; Absolute mouse
AUTOSTART_HEARTBEAT       = 1      ; Heartbeat
AUTOSTART_DISPLAY         = 1      ; Screen resolution
AUTOSTART_TIMESYNC        = 0      ; Time synchronization
AUTOSTART_SHARED_FOLDERS  = 1      ; Shared folders
AUTOSTART_CLIPBOARD       = 1      ; Clipboard
AUTOSTART_GUEST_PROPS     = 1      ; Guest Properties
AUTOSTART_SEAMLESS        = 0      ; Seamless mode

; =============================================================================
; Service settings
; =============================================================================
SHFL_MAX_FOLDERS          = 10     ; Maximum shared folders

; =============================================================================
; Debugging
; =============================================================================
; Debug levels:
; __DEBUG_LEVEL__ = 1  -> Full logging (very verbose output)
; __DEBUG_LEVEL__ = 2  -> Errors only

__DEBUG__               = 1      ; Enabled
__DEBUG_LEVEL__         = 2      ;

__DEBUG_IRQ__           = 0      ; IRQ logging
__DEBUG_HGCM__          = 0      ; HGCM logging
__DEBUG_SF__            = 0      ; SharedFolder
__DEBUG_CB__            = 0      ; ClipBoard
__DEBUG_EVENTS__        = 0      ; Event logging
__DEBUG_MOUSE__         = 0      ; Mouse logging
__DEBUG_SEAMLESS__      = 0
__DEBUG_HB__            = 0      ; Heartbeat guest monitoring
__DEBUG_DISPLAY__       = 0      ; Display screen resolution
__DEBUG_DISPATCHER__    = 0      ; Dispatcher logging