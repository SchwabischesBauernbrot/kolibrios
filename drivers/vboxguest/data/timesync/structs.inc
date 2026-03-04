; =============================================================================
; Time Sync Structures
; =============================================================================

; VMMDevReq_GetHostTime (request type 10)
; Возвращает время хоста в формате 100-наносекундных интервалов с 01.01.1601
; (Windows FILETIME формат, он же RTTIMESPEC в VBox)
struct VMMDEV_GET_HOST_TIME
    header              VMMDEV_HEADER
    time_low            dd ?    ; Младшие 32 бита (100ns units since 1601)
    time_high           dd ?    ; Старшие 32 бита
ends
