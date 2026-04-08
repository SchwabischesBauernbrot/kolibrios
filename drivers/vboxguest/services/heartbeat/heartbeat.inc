; =============================================================================
; Module      : VMMDev Heartbeat Service
; Purpose     : Periodic heartbeat signal sending to host for monitoring
; File        : vmmdev/heartbeat.inc
; Protocol    : Direct VMMDev requests (NO HGCM)
; =============================================================================

svc_heartbeat_name db "HEARTBEAT", 0

; --- Heartbeat Data ---
align 4

vbox_hb_last_send_time  dd 0    ; timer_ticks of last send
vbox_hb_tick_interval   dd 100
vbox_hb_enabled         dd 0

; Static buffers for requests
align 4
vmmdev_heartbeat_configure_s VMMDEV_HEARTBEAT_CONFIGURE \
    <sizeof.VMMDEV_HEARTBEAT_CONFIGURE, \
        VMMDEV_REQUEST_HEADER_VERSION, \
        VMMDEV_REQ_HEARTBEAT_CONFIGURE, \
        0, 0, 0>, \
    0, 0, 0; interval and enabled filled at call time

align 4
vmmdev_heartbeat_s VMMDEV_GUEST_HEARTBEAT \
    <sizeof.VMMDEV_GUEST_HEARTBEAT, \
        VMMDEV_REQUEST_HEADER_VERSION, \
        VMMDEV_REQ_GUEST_HEARTBEAT, \
        0, 0, 0>

; vmmdev_heartbeat_init - Initialize heartbeat subsystem
proc vmmdev_heartbeat_init
    DEBUGF 2, "[VBoxGuest] [Heartbeat] Initializing...\n"

    ; Get physical addresses of buffers
    mov eax, vmmdev_heartbeat_configure_s
    mov [vbox_device.heartbeat_config_virt], eax
    invoke GetPhysAddr
    mov [vbox_device.heartbeat_config_phys], eax
    DEBUGF __DEBUG_HB__, "[VBoxGuest] [Heartbeat] Config packet: virt=0x%x, phys=0x%x\n", \
        vmmdev_heartbeat_configure_s, eax

    mov eax, vmmdev_heartbeat_s
    mov [vbox_device.heartbeat_virt], eax
    invoke GetPhysAddr
    mov [vbox_device.heartbeat_phys], eax
    DEBUGF __DEBUG_HB__, "[VBoxGuest] [Heartbeat] Send packet  : virt=0x%x, phys=0x%x\n", \
        vmmdev_heartbeat_s, eax

    ; Request configuration from host
    call vmmdev_heartbeat_configure
    test eax, eax
    jnz .failed

    DEBUGF 2, "[VBoxGuest] [Heartbeat] Initialized successfully\n"
    xor eax, eax
    ret

.failed:
    DEBUGF 2, "[VBoxGuest] [Heartbeat] Initialization failed: rc=0x%x\n", eax
    ret
endp

; vmmdev_heartbeat_configure - Request heartbeat settings from host and enable monitoring
proc vmmdev_heartbeat_configure uses ebx edi
    DEBUGF __DEBUG_HB__, "[VBoxGuest] [Heartbeat] Configuring...\n"

    mov edi, [vbox_device.heartbeat_config_virt]
    test edi, edi
    jz .bad_ptr

    ; Fill request (header already initialized statically)
    ; Zero rc before sending
    mov dword [edi + VMMDEV_HEARTBEAT_CONFIGURE.header.rc], 0

    ; Request interval from host (0 = use default)
    mov dword [edi + VMMDEV_HEARTBEAT_CONFIGURE.c_ns_interval], 0
    mov dword [edi + VMMDEV_HEARTBEAT_CONFIGURE.c_ns_interval_high], 0

    ; Enable heartbeat
    mov dword [edi + VMMDEV_HEARTBEAT_CONFIGURE.f_enabled], 1

    ; Send request
    mov ebx, [vbox_device.heartbeat_config_phys]
    stdcall vmmdev_send_request, ebx

    ; Check result
    mov eax, [edi + VMMDEV_HEARTBEAT_CONFIGURE.header.rc]
    test eax, eax
    js .error

    ; Get interval from host (if returned)
    mov eax, [edi + VMMDEV_HEARTBEAT_CONFIGURE.c_ns_interval]
    mov edx, [edi + VMMDEV_HEARTBEAT_CONFIGURE.c_ns_interval_high]

    ; Convert nanoseconds to ticks
    ; Assume timer tick = 10ms = 10,000,000 ns
    ; Divide ns by 10,000,000 to get ticks
    test eax, eax
    jz .use_default
    test edx, edx
    jnz .use_default  ; If interval > 4.2 seconds, use default

    ; eax = nanoseconds, convert to ticks (10ms)
    ; ticks = ns / 10,000,000
    ; proper division: 10,000,000 / 10,000 = 1000 (ticks in 10ms)
    mov ebx, 10000
    xor edx, edx
    div ebx              ; eax = eax / 10000 (microseconds)
    mov ebx, 1000
    xor edx, edx
    div ebx              ; eax = eax / 1000 (ticks 10ms)
    test eax, eax
    jz .use_default

    mov [vbox_hb_tick_interval], eax
    DEBUGF __DEBUG_HB__, "[VBoxGuest] [Heartbeat] Interval set to %d ticks\n", eax
    jmp .enabled

.use_default:
    DEBUGF __DEBUG_HB__, "[VBoxGuest] [Heartbeat] Using default interval: %d ticks\n", \
        [vbox_hb_tick_interval]

.enabled:
    ; Enable heartbeat
    mov dword [vbox_hb_enabled], 1
    DEBUGF 2, "[VBoxGuest] [Heartbeat] Enabled\n"
    xor eax, eax
    ret

.error:
    DEBUGF 2, "[VBoxGuest] [Heartbeat] Configure failed: rc=0x%x\n", eax
    ret

.bad_ptr:
    DEBUGF 2, "[VBoxGuest] [Heartbeat] Configure: bad pointer\n"
    mov eax, VERR_INVALID_POINTER
    ret
endp

; vmmdev_heartbeat_send - Send heartbeat to host
proc vmmdev_heartbeat_send uses ebx edi
    mov edi, [vbox_device.heartbeat_virt]
    mov ebx, [vbox_device.heartbeat_phys]
    test edi, edi
    jz .bad_ptr
    test ebx, ebx
    jz .bad_ptr

    ; Zero rc before sending
    mov dword [edi + VMMDEV_GUEST_HEARTBEAT.header.rc], 0

    ; DEBUGF __DEBUG_HB__, "[VBoxGuest] [Heartbeat] Sending...\n"

    ; Send request
    stdcall vmmdev_send_request, ebx

    ; Check result
    mov eax, [edi + VMMDEV_GUEST_HEARTBEAT.header.rc]
    test eax, eax
    js .error

    ; DEBUGF __DEBUG_HB__, "[VBoxGuest] [Heartbeat] Sent successfully\n"
    xor eax, eax
    ret

.error:
    DEBUGF 2, "[VBoxGuest] [Heartbeat] Send failed: rc=0x%x\n", eax
    ret

.bad_ptr:
    DEBUGF 2, "[VBoxGuest] [Heartbeat] Send: bad pointer virt=0x%x phys=0x%x\n", edi, ebx
    mov eax, VERR_INVALID_POINTER
    ret
endp

proc vmmdev_heartbeat_tick
    cmp dword [vbox_hb_enabled], 0
    je .done

    invoke GetTimerTicks            ; eax = timer_ticks
    sub eax, [vbox_hb_last_send_time]
    cmp eax, [vbox_hb_tick_interval]
    jb .done

    invoke GetTimerTicks            ; eax = current time to update last_send_time
    mov [vbox_hb_last_send_time], eax

    call vmmdev_heartbeat_send
    test eax, eax
    jz .done

    DEBUGF 2, "[VBoxGuest] [Heartbeat] Tick: send error 0x%x\n", eax

.done:
    ret
endp

; vmmdev_heartbeat_disable - Disable heartbeat (on driver unload)
proc vmmdev_heartbeat_disable uses ebx edi

    DEBUGF 2, "[VBoxGuest] [Heartbeat] Disabling...\n"

    ; Clear local flag
    mov dword [vbox_hb_enabled], 0

    mov edi, [vbox_device.heartbeat_config_virt]
    test edi, edi
    jz .bad_ptr

    ; Zero rc
    mov dword [edi + VMMDEV_HEARTBEAT_CONFIGURE.header.rc], 0

    ; Disable on host
    mov dword [edi + VMMDEV_HEARTBEAT_CONFIGURE.f_enabled], 0
    mov dword [edi + VMMDEV_HEARTBEAT_CONFIGURE.c_ns_interval], 0
    mov dword [edi + VMMDEV_HEARTBEAT_CONFIGURE.c_ns_interval_high], 0

    ; Send request
    mov ebx, [vbox_device.heartbeat_config_phys]
    stdcall vmmdev_send_request, ebx

    mov eax, [edi + VMMDEV_HEARTBEAT_CONFIGURE.header.rc]
    test eax, eax
    js .error

    DEBUGF 2, "[VBoxGuest] [Heartbeat] Disabled\n"
    xor eax, eax
    ret

.error:
    DEBUGF 2, "[VBoxGuest] [Heartbeat] Disable failed: rc=0x%x\n", eax
    ret

.bad_ptr:
    mov eax, VERR_INVALID_POINTER
    ret
endp

REGISTER_SERVICE svc_heartbeat_name, 0, 0, \
    vmmdev_heartbeat_init, 0, vmmdev_heartbeat_disable, 0, vmmdev_heartbeat_tick, AUTOSTART_HEARTBEAT
