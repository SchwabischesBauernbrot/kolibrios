; =============================================================================
; Time Sync Structures
; =============================================================================

; VMMDevReq_GetHostTime (request type 10)
; Returns host time as 100-nanosecond intervals since 01/01/1601
; (Windows FILETIME format, aka RTTIMESPEC in VBox)
struct VMMDEV_GET_HOST_TIME
    header              VMMDEV_HEADER
    time_low            dd ?    ; Low 32 bits (100ns units since 1601)
    time_high           dd ?    ; High 32 bits
ends
