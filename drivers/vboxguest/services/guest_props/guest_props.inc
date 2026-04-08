; =============================================================================
; Модуль      : VBox Guest Properties Service
; Назначение  : Обмен ключ-значение свойствами между хостом и гостем
; Файл        : services/guest_props/guest_props.inc
; Протокол    : HGCM (VBoxGuestPropSvc)
;
; Функционал:
;   - Подключение к HGCM сервису VBoxGuestPropSvc
;   - Установка начальных свойств гостевой ОС
;   - GET_PROP / SET_PROP_VALUE / DEL_PROP / ENUM_PROPS
;
; Стандартные свойства (устанавливаются при инициализации):
;   /VirtualBox/GuestInfo/OS/Product     = "KolibriOS"
;   /VirtualBox/GuestInfo/OS/Release     = "1.0"
;   /VirtualBox/GuestAdd/VersionExt      = "1.0.0"
;   /VirtualBox/GuestAdd/Revision        = "1"
;
; Аналог в Linux: VBoxService --property
; =============================================================================

svc_guestprop_name db "GUEST_PROPS", 0

; HGCM service name on host
align 4
sz_guestprop_hgcm_service db 'VBoxGuestPropSvc', 0

; --- Guest Properties Data ---
align 4
gp_state GUEST_PROP_STATE

; Буферы выделяются динамически в guestprop_init, указатели в gp_state

; --- Строки стандартных свойств ---
align 4
gp_key_os_product   db '/VirtualBox/GuestInfo/OS/Product', 0
gp_val_os_product   db 'KolibriOS', 0

gp_key_os_release   db '/VirtualBox/GuestInfo/OS/Release', 0
gp_val_os_release   db '1.0', 0

gp_key_version      db '/VirtualBox/GuestAdd/VersionExt', 0
gp_val_version      db '1.0.0', 0

gp_key_revision     db '/VirtualBox/GuestAdd/Revision', 0
gp_val_revision     db '1', 0

; guestprop_init - Инициализация сервиса Guest Properties
proc guestprop_init uses ebx ecx edx esi edi
    DEBUGF 2, "[VBoxGuest] [GuestProp] Initializing...\n"

    ; Проверка что HGCM готов
    mov eax, [vbox_device.hgcm_connect_virt]
    test eax, eax
    jz .hgcm_not_ready

    ; Уже подключены?
    cmp dword [gp_state.connected], 1
    je .already_connected

    ; --- Выделить буферы ---
    invoke KernelAlloc, 4096                ; gp_enum_buf (page-aligned для HGCM)
    test eax, eax
    jz .alloc_fail
    mov [gp_state.enum_buf_ptr], eax

    invoke KernelAlloc, 4096                ; small_bufs: parms+name+value+flags
    test eax, eax
    jz .alloc_fail_free1
    mov [gp_state.small_bufs_ptr], eax

    ; Вычислить указатели внутри small_bufs
    lea ecx, [eax + 0]
    mov [gp_state.parms_ptr], ecx           ; +0:    48 байт (sizeof.HGCM_PARM * 4)
    lea ecx, [eax + 48]
    mov [gp_state.name_buf_ptr], ecx        ; +48:  256 байт
    lea ecx, [eax + 304]
    mov [gp_state.value_buf_ptr], ecx       ; +304: 1024 байт
    lea ecx, [eax + 1328]
    mov [gp_state.flags_buf_ptr], ecx       ; +1328: 128 байт

    DEBUGF 2, "[VBoxGuest] [GuestProp] Buffers allocated\n"

    ; Подключиться к HGCM сервису
    DEBUGF 2, "[VBoxGuest] [GuestProp] Connecting to '%s'...\n", sz_guestprop_hgcm_service
    stdcall hgcm_connect, sz_guestprop_hgcm_service
    test eax, eax
    jz .connect_failed

    mov [gp_state.client_id], eax
    mov dword [gp_state.connected], 1
    DEBUGF 2, "[VBoxGuest] [GuestProp] Connected, client_id=%d\n", eax

    ; Установить начальные свойства
    call guestprop_set_initial_props

    DEBUGF 2, "[VBoxGuest] [GuestProp] Initialized OK\n"
    xor eax, eax
    ret

.connect_failed:
    DEBUGF 2, "[VBoxGuest] [GuestProp] HGCM connect failed\n"
    call guestprop_free_bufs
    mov eax, VERR_HGCM_SERVICE_NOT_FOUND
    ret

.alloc_fail_free1:
    invoke KernelFree, [gp_state.enum_buf_ptr]
    mov dword [gp_state.enum_buf_ptr], 0
.alloc_fail:
    DEBUGF 2, "[VBoxGuest] [GuestProp] KernelAlloc failed\n"
    mov eax, VERR_NO_MEMORY
    ret

.hgcm_not_ready:
    DEBUGF 2, "[VBoxGuest] [GuestProp] HGCM not ready\n"
    mov eax, VERR_NOT_READY
    ret

.already_connected:
    DEBUGF 2, "[VBoxGuest] [GuestProp] Already connected\n"
    xor eax, eax
    ret
endp

; guestprop_set_initial_props - Установить стандартные свойства ОС
proc guestprop_set_initial_props uses eax
    DEBUGF 2, "[VBoxGuest] [GuestProp] Setting initial properties...\n"

    stdcall guestprop_set, gp_key_os_product, gp_val_os_product
    stdcall guestprop_set, gp_key_os_release, gp_val_os_release
    stdcall guestprop_set, gp_key_version, gp_val_version
    stdcall guestprop_set, gp_key_revision, gp_val_revision

    DEBUGF 2, "[VBoxGuest] [GuestProp] Initial properties set\n"
    ret
endp

; guestprop_set - Установить свойство (SET_PROP_VALUE, fn=4)
proc guestprop_set stdcall uses ebx ecx edx esi edi, name_ptr:dword, value_ptr:dword
    cmp dword [gp_state.connected], 0
    je .not_connected

    DEBUGF 2, "[VBoxGuest] [GuestProp] SET '%s' = '%s'\n", [name_ptr], [value_ptr]

    mov edi, [gp_state.parms_ptr]

    ; parm[0] = name (linaddr IN)
    stdcall hgcm_strlen, [name_ptr]
    inc eax                         ; +null
    stdcall hgcm_param_linaddr_in, edi, [name_ptr], eax
    add edi, sizeof.HGCM_PARM

    ; parm[1] = value (linaddr IN)
    stdcall hgcm_strlen, [value_ptr]
    inc eax                         ; +null
    stdcall hgcm_param_linaddr_in, edi, [value_ptr], eax

    ; Вызвать HGCM
    stdcall hgcm_call32_pagelist, [gp_state.client_id], GUEST_PROP_FN_SET_PROP_VALUE, [gp_state.parms_ptr], GUEST_PROP_SET_VALUE_PARM_COUNT
    test eax, eax
    jnz .failed

    DEBUGF 2, "[VBoxGuest] [GuestProp] SET OK\n"
    xor eax, eax
    ret

.not_connected:
    mov eax, VERR_NOT_READY
    ret
.failed:
    DEBUGF 2, "[VBoxGuest] [GuestProp] SET failed: 0x%x\n", eax
    ret

; strlen(esi) -> eax
endp

; guestprop_set_with_flags - Установить свойство с флагами (SET_PROP, fn=2)
proc guestprop_set_with_flags stdcall uses ebx ecx edx esi edi, name_ptr:dword, value_ptr:dword, flags_ptr:dword
    cmp dword [gp_state.connected], 0
    je .not_connected

    mov edi, [gp_state.parms_ptr]

    ; parm[0] = name
    stdcall hgcm_strlen, [name_ptr]
    inc eax
    stdcall hgcm_param_linaddr_in, edi, [name_ptr], eax
    add edi, sizeof.HGCM_PARM

    ; parm[1] = value
    stdcall hgcm_strlen, [value_ptr]
    inc eax
    stdcall hgcm_param_linaddr_in, edi, [value_ptr], eax
    add edi, sizeof.HGCM_PARM

    ; parm[2] = flags
    stdcall hgcm_strlen, [flags_ptr]
    inc eax
    stdcall hgcm_param_linaddr_in, edi, [flags_ptr], eax

    stdcall hgcm_call32_pagelist, [gp_state.client_id], GUEST_PROP_FN_SET_PROP, [gp_state.parms_ptr], GUEST_PROP_SET_PARM_COUNT
    ret

.not_connected:
    mov eax, VERR_NOT_READY
    ret

endp

proc hgcm_strlen uses esi, str_ptr:dword
    mov esi, [str_ptr]
    xor eax, eax
@@: cmp byte [esi], 0
    je @f
    inc esi
    inc eax
    jmp @b
@@: ret
endp

; guestprop_disable - Отключение сервиса
proc guestprop_disable uses edi
    DEBUGF 2, "[VBoxGuest] [GuestProp] Disabling...\n"

    cmp dword [gp_state.connected], 0
    je .done

    stdcall hgcm_disconnect, [gp_state.client_id]

    mov dword [gp_state.connected], 0
    mov dword [gp_state.client_id], 0

    ; Освободить буферы
    call guestprop_free_bufs

    DEBUGF 2, "[VBoxGuest] [GuestProp] Disabled\n"
.done:
    xor eax, eax
    ret
endp

; guestprop_free_bufs - Освободить буферы Guest Properties
proc guestprop_free_bufs
    cmp dword [gp_state.enum_buf_ptr], 0
    je @f
    invoke KernelFree, [gp_state.enum_buf_ptr]
    mov dword [gp_state.enum_buf_ptr], 0
@@:
    cmp dword [gp_state.small_bufs_ptr], 0
    je @f
    invoke KernelFree, [gp_state.small_bufs_ptr]
    mov dword [gp_state.small_bufs_ptr], 0
    ; Обнулить указатели-потомки
    mov dword [gp_state.parms_ptr], 0
    mov dword [gp_state.name_buf_ptr], 0
    mov dword [gp_state.value_buf_ptr], 0
    mov dword [gp_state.flags_buf_ptr], 0
@@:
    ret
endp

REGISTER_SERVICE svc_guestprop_name, GUEST_PROP_EVENT_MASK, GUEST_PROP_CAPS_MASK, \
    guestprop_init, 0, guestprop_disable, 0, 0, AUTOSTART_GUEST_PROPS
