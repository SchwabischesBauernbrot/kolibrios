; =============================================================================
; Time Sync Constants
; =============================================================================
VMMDEV_REQ_GET_HOST_TIME        equ 10  ; VMMDevReq_GetHostTime

; Sync interval: 6000 ticks * 10ms = 60 sec
TIMESYNC_INTERVAL_TICKS         equ 6000

; Maximum allowed drift (100ms in nanoseconds / 100)
TIMESYNC_MAX_DRIFT_NS100        equ 1000000

; Flag: no VMMDev events, purely timer-based
TIMESYNC_EVENT_MASK             equ 0

; Cumulative masks (timesync requires no events or caps)
VBOXGUEST_EVENTS_OR_MASK equ ( VBOXGUEST_EVENTS_OR_MASK or TIMESYNC_EVENT_MASK )
