; =============================================================================
; Запрос: HeartbeatConfigure (VMMDevReq_HeartbeatConfigure = 60)
; Структура VMMDevReqHeartbeat
; cNsInterval - /* OUT: интервал в наносекундах */
; f_enabled - флаг включения
; =============================================================================
struct VMMDEV_HEARTBEAT_CONFIGURE
    header              VMMDEV_HEADER
    c_ns_interval       dd ?    ; Интервал в наносекундах (младшая часть)
    c_ns_interval_high  dd ?    ; Интервал в наносекундах (старшая часть)
    f_enabled           dd ?    ; bool(byte) + выравнивание, 1 = включить, 0 = выключить
ends ; 24 + 12 байт
; AssertCompileSize(VMMDevReqHeartbeat, 24+12);

; =============================================================================
; Запрос: GuestHeartbeat (VMMDevReq_GuestHeartbeat = 61)
; =============================================================================
struct VMMDEV_GUEST_HEARTBEAT
    header              VMMDEV_HEADER
ends ; 24 bytes
