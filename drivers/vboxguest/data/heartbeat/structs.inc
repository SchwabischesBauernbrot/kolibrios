; =============================================================================
; Request: HeartbeatConfigure (VMMDevReq_HeartbeatConfigure = 60)
; VMMDevReqHeartbeat structure
; cNsInterval - /* OUT: interval in nanoseconds */
; f_enabled - enable flag
; =============================================================================
struct VMMDEV_HEARTBEAT_CONFIGURE
    header              VMMDEV_HEADER
    c_ns_interval       dd ?    ; Interval in nanoseconds (low part)
    c_ns_interval_high  dd ?    ; Interval in nanoseconds (high part)
    f_enabled           dd ?    ; bool(byte) + alignment, 1 = enable, 0 = disable
ends ; 24 + 12 bytes
; AssertCompileSize(VMMDevReqHeartbeat, 24+12);

; =============================================================================
; Request: GuestHeartbeat (VMMDevReq_GuestHeartbeat = 61)
; =============================================================================
struct VMMDEV_GUEST_HEARTBEAT
    header              VMMDEV_HEADER
ends ; 24 bytes
