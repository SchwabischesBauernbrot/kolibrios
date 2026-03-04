; =============================================================================
; Time Sync Constants
; =============================================================================
VMMDEV_REQ_GET_HOST_TIME        equ 10  ; VMMDevReq_GetHostTime

; Интервал синхронизации: 6000 тиков * 10ms = 60 сек
TIMESYNC_INTERVAL_TICKS         equ 6000

; Максимальное допустимое расхождение (100ms в наносекундах / 100)
TIMESYNC_MAX_DRIFT_NS100        equ 1000000

; Флаг: нет событий VMMDev, чисто по таймеру
TIMESYNC_EVENT_MASK             equ 0

; Накопительные маски (timesync не требует событий и caps)
VBOXGUEST_EVENTS_OR_MASK equ ( VBOXGUEST_EVENTS_OR_MASK or TIMESYNC_EVENT_MASK )
