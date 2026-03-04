; =============================================================================
; Модуль      : HGCM Core
; Назначение  : HGCM: init packets + connect/disconnect + общий send_request
; Файл        : hgcm/hgcm.inc
; =============================================================================
; -----------------------------------------------------------------------------
; Макрос: hgcm_prepare_header
; Назначение: заполнить VMMDevRequestHeader внутри HGCM request
; -----------------------------------------------------------------------------
macro hgcm_prepare_header req_ptr, req_size, req_type
{
    mov dword [req_ptr + HGCM_HEADER.header.size],         req_size
    mov dword [req_ptr + HGCM_HEADER.header.version],      VMMDEV_REQUEST_HEADER_VERSION
    mov dword [req_ptr + HGCM_HEADER.header.request_type], req_type
    mov dword [req_ptr + HGCM_HEADER.header.rc],           VERR_GENERAL_FAILURE ; 0 ;VERR_NOT_READY
    mov dword [req_ptr + HGCM_HEADER.header.reserved1],    0
    mov dword [req_ptr + HGCM_HEADER.header.f_requestor],  VMMDEV_REQUESTOR_VBOXGUEST

    mov dword [req_ptr + HGCM_HEADER.flags],  0
    mov dword [req_ptr + HGCM_HEADER.result], 0
}

; -----------------------------------------------------------------------------
; hgcm_init_packets — выделить и привязать буферы HGCM (KernelAlloc)
;
; Выделяем:
;   1 страница (4096) для connect + disconnect (помещаются вместе)
;   1 страница (4096) для hgcm_call_s (embedded)
;   N страниц для hgcm_call_pl_s (pagelist)
; -----------------------------------------------------------------------------
proc hgcm_init_packets uses ebx

    ; --- Страница для connect + disconnect ---
    invoke KernelAlloc, PAGE_SIZE
    test eax, eax
    jz .alloc_fail

    ; connect = начало страницы
    mov [vbox_device.hgcm_connect_virt], eax
    invoke GetPhysAddr
    mov [vbox_device.hgcm_connect_phys], eax

    ; disconnect = connect_virt + sizeof.HGCM_CONNECT (выровнено на 4)
    mov eax, [vbox_device.hgcm_connect_virt]
    add eax, ((sizeof.HGCM_CONNECT + 3) and (not 3))
    mov [vbox_device.hgcm_disconnect_virt], eax
    invoke GetPhysAddr
    mov [vbox_device.hgcm_disconnect_phys], eax

    ; --- Страница для embedded call ---
    invoke KernelAlloc, PAGE_SIZE
    test eax, eax
    jz .alloc_fail_free1

    mov [vbox_device.hgcm_call_virt], eax
    invoke GetPhysAddr
    mov [vbox_device.hgcm_call_phys], eax

    ; --- Буфер для pagelist call
    invoke KernelAlloc, HGCM_PL_BUF_SIZE
    test eax, eax
    jz .alloc_fail_free2

    mov [vbox_device.hgcm_call_pl_virt], eax
    invoke GetPhysAddr
    mov [vbox_device.hgcm_call_pl_phys], eax

    DEBUGF 2, "[VBoxGuest] [HGCM] Packets allocated: connect=0x%x call=0x%x pl=0x%x\n", \
        [vbox_device.hgcm_connect_virt], [vbox_device.hgcm_call_virt], [vbox_device.hgcm_call_pl_virt]

    xor eax, eax
    ret

.alloc_fail_free2:
    invoke KernelFree, [vbox_device.hgcm_call_virt]
.alloc_fail_free1:
    invoke KernelFree, [vbox_device.hgcm_connect_virt]
.alloc_fail:
    DEBUGF 2, "[VBoxGuest] [HGCM] ERROR: KernelAlloc failed for HGCM packets\n"
    mov eax, VERR_NO_MEMORY
    ret
endp

; -----------------------------------------------------------------------------
; hgcm_free_packets — освободить буферы HGCM
; -----------------------------------------------------------------------------
proc hgcm_free_packets
    ; Pagelist call buffer
    cmp dword [vbox_device.hgcm_call_pl_virt], 0
    je @f
    invoke KernelFree, [vbox_device.hgcm_call_pl_virt]
    mov dword [vbox_device.hgcm_call_pl_virt], 0
@@:
    ; Embedded call buffer
    cmp dword [vbox_device.hgcm_call_virt], 0
    je @f
    invoke KernelFree, [vbox_device.hgcm_call_virt]
    mov dword [vbox_device.hgcm_call_virt], 0
@@:
    ; Connect+disconnect page
    cmp dword [vbox_device.hgcm_connect_virt], 0
    je @f
    invoke KernelFree, [vbox_device.hgcm_connect_virt]
    mov dword [vbox_device.hgcm_connect_virt], 0
    mov dword [vbox_device.hgcm_disconnect_virt], 0
@@:
    ret
endp

; -----------------------------------------------------------------------------
; hgcm_init инициализация HGCM подсистемы
; -----------------------------------------------------------------------------
proc hgcm_init
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] Initializing HGCM subsystem\n"

    ; Инициализируем пакеты
    call hgcm_init_packets

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] Initialization complete\n"
    ret
endp

; hgcm_send_request — отправить HGCM request через VMMDev + обработать ASYNC
proc hgcm_send_request uses ebx ecx edx esi edi, request_ptr:dword
    mov esi, [request_ptr]
    test esi, esi
    jz .bad_ptr

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] Sending request type=0x%x\n", [esi + HGCM_HEADER.header.request_type]

    ; phys адрес запроса
    mov eax, esi
    invoke GetPhysAddr
    test eax, eax
    jz .phys_failed
    mov edx, eax

    ; отправка VMMDev (submit-only, хост обновляет пакет через MMIO)
    stdcall vmmdev_send_request, edx

    ; транспортный rc
    mov eax, [esi + HGCM_HEADER.header.rc]
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] Transport RC: 0x%x\n", eax

    cmp eax, VINF_HGCM_ASYNC_EXECUTE
    je .async

    ; если rc < 0 — ошибка транспорта
    test eax, eax
    js .transport_error

    ; sync ok -> проверяем service result
    jmp .check_service

.async:
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] Request is async, waiting...\n"
    stdcall hgcm_wait_async, esi
    test eax, eax
    jnz .async_failed

    ; после async: транспортный rc
    mov eax, [esi + HGCM_HEADER.header.rc]
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] Post-async transport RC: 0x%x\n", eax
    test eax, eax
    js .transport_error_after_async

.check_service:
    ; результат сервиса
    mov eax, [esi + HGCM_HEADER.result]
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] Service result: 0x%x\n", eax
    test eax, eax
    js .service_error

    xor eax, eax
    ret

.bad_ptr:
    mov eax, VERR_INVALID_POINTER
    ret

.phys_failed:
    mov eax, VERR_INVALID_POINTER
    ret

.transport_error:
    ret

.transport_error_after_async:
    ret

.service_error:
    ret

.async_failed:
    ret
endp

; hgcm_connect — подключение к HGCM сервису
proc hgcm_connect uses ebx ecx edx esi edi, service_name:dword
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] Connecting to service: %s\n", [service_name]

    mov edi, [vbox_device.hgcm_connect_virt]
    test edi, edi
    jz .failed

    ; header
    hgcm_prepare_header edi, sizeof.HGCM_CONNECT, VMMDEV_HGCM_CONNECT

    ; location
    mov dword [edi + HGCM_CONNECT.location_type], HGCM_LOC_TYPE_PREDEFINED

    ; очистить service_name буфер
    push edi
    lea edi, [edi + HGCM_CONNECT.service_name]
    xor eax, eax
    mov ecx, HGCM_SERVICE_NAME_MAX / 4
    rep stosd
    pop edi

    ; копировать ASCII имя сервиса
    mov esi, [service_name]
    push edi
    lea edi, [edi + HGCM_CONNECT.service_name]
    mov ecx, HGCM_SERVICE_NAME_MAX - 1
.copy_name:
    lodsb
    test al, al
    jz .name_done
    stosb
    loop .copy_name
.name_done:
    xor al, al
    stosb
    pop edi

    ; client_id = 0
    mov dword [edi + HGCM_CONNECT.client_id], 0

    ; отправить
    stdcall hgcm_send_request, [vbox_device.hgcm_connect_virt]
    test eax, eax
    jnz .failed

    mov eax, [edi + HGCM_CONNECT.client_id]
    test eax, eax
    jz .failed

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] Connected, client_id=0x%x\n", eax
    ret

.failed:
    DEBUGF 2, "[VBoxGuest] [HGCM] Connect failed\n"
    xor eax, eax
    ret
endp

; hgcm_disconnect — отключение клиента HGCM
proc hgcm_disconnect uses edi, client_id:dword
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] Disconnecting client: 0x%x\n", [client_id]

    mov edi, [vbox_device.hgcm_disconnect_virt]
    test edi, edi
    jz .bad

    hgcm_prepare_header edi, sizeof.HGCM_DISCONNECT, VMMDEV_HGCM_DISCONNECT

    mov eax, [client_id]
    mov [edi + HGCM_DISCONNECT.client_id], eax

    stdcall hgcm_send_request, [vbox_device.hgcm_disconnect_virt]
    ret

.bad:
    mov eax, VERR_INVALID_POINTER
    ret
endp
