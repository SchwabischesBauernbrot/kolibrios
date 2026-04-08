; =============================================================================
; Module     : VBoxGuest driver graceful shutdown
; Purpose    : Deinitialize all subsystems on driver unload (DRV_EXIT)
; File       : sys/shutdown.inc
; Order      : Modeled after Linux vbg_core_exit to avoid hangs
; =============================================================================

; Full VBoxGuest driver deinitialization (called on DRV_EXIT)
proc sys_shutdown

    DEBUGF 2, "[VBoxGuest] Shutdown started\n"

    ; 1. Stop all services (send notifications to host)
    call dispatcher_disable_all
    DEBUGF 2, "[VBoxGuest] All services disabled\n"

    ; 2. Stop timer (BEFORE IRQ detach, otherwise tick fires during cleanup)
    call timer_stop
    DEBUGF 2, "[VBoxGuest] Timer stopped\n"

    ; 3. Remove IRQ handler MUST be before freeing buffers
    ; ISR must not write to memory being freed
;    call vbox_irq_detach
;    DEBUGF 2, "[VBoxGuest] IRQ handler detached\n"

    ; 4. Reset event and capabilities masks on host (mask = 0)
    xor eax, eax
    mov [dispatcher_active_events], eax
    call vmmdev_update_event_filter
    DEBUGF 2, "[VBoxGuest] Event filter cleared\n"

    mov [dispatcher_active_caps], eax
    call vmmdev_update_capabilities
    DEBUGF 2, "[VBoxGuest] Capabilities cleared\n"

    ; 5. Free packets (AFTER IRQ detach - ISR no longer writes to them)
    call hgcm_free_packets
    DEBUGF 2, "[VBoxGuest] HGCM packets freed\n"

    call vmmdev_free_packets
    DEBUGF 2, "[VBoxGuest] VMMDev packets freed\n"

    DEBUGF 2, "[VBoxGuest] Shutdown complete\n"

    xor eax, eax
    ret
endp
