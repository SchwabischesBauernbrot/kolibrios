; =============================================================================
; Module      : Dispatcher Macros
; File        : core/dispatcher_macros.inc
; Purpose     : Macros for auto-registration of VBoxGuest services
; =============================================================================

; SERVICE_ENTRY structure (52 bytes = 13 DWORD)
struct SERVICE_ENTRY
    id              dd ?    ; +0:  Unique ID (auto-increment)
    name_ptr        dd ?    ; +4:  Pointer to name string
    event_mask      dd ?    ; +8:  VMMDev event mask
    caps_mask       dd ?    ; +12: Guest capabilities mask
    enabled         dd ?    ; +16: 0=disabled, 1=enabled
    autostart       dd ?    ; +20: 1=start with driver, 0=via vboxctrl
    fn_init         dd ?    ; +24: Initialization (or 0)
    fn_enable       dd ?    ; +28: Enable (or 0)
    fn_disable      dd ?    ; +32: Disable (or 0)
    fn_on_event     dd ?    ; +36: IRQ handler (or 0)
    fn_on_tick      dd ?    ; +40: Tick handler (or 0)
    hgcm_wakeup_event    dd ? ; +44: Event handle for waking HGCM thread from IRQ
    hgcm_wakeup_event_id dd ? ; +48: Event euid for waking HGCM thread from IRQ
ends

; Alias for code using SERVICE_ENTRY_SIZE
SERVICE_ENTRY_SIZE = sizeof.SERVICE_ENTRY

; =============================================================================
; Initialize service list (empty)
; =============================================================================
__SERVICES_LIST__ equ

; =============================================================================
; REGISTER_SERVICE - Register a service
; ID is assigned automatically (1, 2, 3, ...)
; =============================================================================
; This allows correct IRP/forward operation
; =============================================================================
macro REGISTER_SERVICE svc_name, event_mask, caps_mask, fn_init, fn_enable, fn_disable, fn_on_event, fn_on_tick, autostart
{
    ; Add to list with | as separator
    ; Format: name|evmask|capmask|init|enable|disable|onevent|ontick|autostart
    match any, __SERVICES_LIST__ \{
        __SERVICES_LIST__ equ __SERVICES_LIST__,svc_name|event_mask|caps_mask|fn_init|fn_enable|fn_disable|fn_on_event|fn_on_tick|autostart
    \}
    match , __SERVICES_LIST__ \{
        __SERVICES_LIST__ equ svc_name|event_mask|caps_mask|fn_init|fn_enable|fn_disable|fn_on_event|fn_on_tick|autostart
    \}
}

; =============================================================================
; BUILD_SERVICE_TABLE - Generate service table
; Creates:
;   services_table      - SERVICE_ENTRY array
;   services_table_end  - end label
;   services_count      - number of services (dd)
; =============================================================================
macro BUILD_SERVICE_TABLE
{
    align 4
    services_table:

    ; Check: are there any services?
    match , __SERVICES_LIST__ \{
        display 'WARNING: No services registered!', 13, 10
    \}

    ; Generate entries
    match list, __SERVICES_LIST__ \{
        __BUILD_ENTRIES__ list
    \}

    services_table_end:
    services_count dd __BUILD_ID__
}

; =============================================================================
; Helper macro for building entries
; =============================================================================

__BUILD_ID__ = 0

macro __BUILD_ENTRIES__ [entry]
{
    forward
        __BUILD_ID__ = __BUILD_ID__ + 1
        ; Parse entry with | delimiter
        ; Format: name|evmask|capmask|init|enable|disable|onevent|ontick|autostart
        match _name|_evmask|_capmask|_init|_enable|_disable|_onevent|_ontick|_auto, entry \{
            dd __BUILD_ID__  ; id
            dd _name         ; name_ptr
            dd _evmask       ; event_mask
            dd _capmask      ; caps_mask
            dd 0             ; enabled = 0
            dd _auto         ; autostart
            dd _init         ; fn_init
            dd _enable       ; fn_enable
            dd _disable      ; fn_disable
            dd _onevent      ; fn_on_event
            dd _ontick       ; fn_on_tick
            dd 0             ; hgcm_wakeup_event (filled by service at runtime)
            dd 0             ; hgcm_wakeup_event_id
        \}
}
