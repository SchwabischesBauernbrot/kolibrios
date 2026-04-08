; =============================================================================
; Clipboard Listener + IOCTL handlers
;
; Файл: services/clipboard/clipboard_listener.inc
;
; Listener: async MSG_OLD_GET_WAIT для получения сообщений от хоста
; IOCTL: clip_ioctl_status, clip_ioctl_read, clip_ioctl_write
; =============================================================================

; Размер пакета: HGCM_CALL(44) + 2 * HGCM_PARM(12) = 68
CLIP_LISTEN_PKT_SIZE = sizeof.HGCM_CALL + (VBOX_SHCL_CPARMS_MSG_OLD_GET_WAIT * sizeof.HGCM_PARM)

; Смещения параметров от начала пакета
CLIP_LISTEN_PARM0 = sizeof.HGCM_CALL                       ; offset 44: msg_type
CLIP_LISTEN_PARM1 = sizeof.HGCM_CALL + sizeof.HGCM_PARM   ; offset 56: formats

; Начальный размер буфера для HGCM DATA_READ (retry с большим если не хватит)
CLIP_INITIAL_BUF_SIZE = 65536   ; 64KB

; Максимум символов для debug вывода
CLIP_DEBUG_MAX_CHARS = 200

; Статический буфер для cp866-вывода (UTF-16LE -> cp866)
align 4
clip_ascii_buf rb CLIP_DEBUG_MAX_CHARS + 4

; Host clipboard state (set by async listener, read by IOCTL)
align 4
clip_host_new       dd 0        ; 1 = host clipboard changed since last CLIP_READ

; Guest -> host buffered data (set by CLIP_WRITE, sent on host READ_DATA)
align 4
clip_guest_buf_ptr  dd 0        ; KernelAlloc'd buffer, or 0
clip_guest_buf_size dd 0        ; data size in bytes
clip_guest_buf_fmt  dd 0        ; VBOX_SHCL_FMT_*

; clipboard_listener_submit - Отправить MSG_OLD_GET_WAIT (async)
proc clipboard_listener_submit uses ebx edx edi
    mov edi, [clip_state.listen_pkt_virt]
    test edi, edi
    jz .bad_ptr

    ; --- Заполнить HGCM_CALL заголовок ---
    hgcm_prepare_header edi, CLIP_LISTEN_PKT_SIZE, VMMDEV_HGCM_CALL32

    mov eax, [clip_state.client_id]
    mov [edi + HGCM_CALL.client_id], eax
    mov dword [edi + HGCM_CALL.function], VBOX_SHCL_GUEST_FN_MSG_OLD_GET_WAIT
    mov dword [edi + HGCM_CALL.param_count], VBOX_SHCL_CPARMS_MSG_OLD_GET_WAIT

    ; --- parm[0]: msg_type (32BIT, OUT) ---
    mov dword [edi + CLIP_LISTEN_PARM0 + HGCM_PARM.type], HGCM_PARM_TYPE_32BIT
    mov dword [edi + CLIP_LISTEN_PARM0 + HGCM_PARM.u.value32], 0
    mov dword [edi + CLIP_LISTEN_PARM0 + HGCM_PARM.u.value32 + 4], 0

    ; --- parm[1]: formats (32BIT, OUT) ---
    mov dword [edi + CLIP_LISTEN_PARM1 + HGCM_PARM.type], HGCM_PARM_TYPE_32BIT
    mov dword [edi + CLIP_LISTEN_PARM1 + HGCM_PARM.u.value32], 0
    mov dword [edi + CLIP_LISTEN_PARM1 + HGCM_PARM.u.value32 + 4], 0

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Submitting MSG_OLD_GET_WAIT (async)...\n"

    stdcall vmmdev_send_request, [clip_state.listen_pkt_phys]

    mov eax, [edi + HGCM_HEADER.header.rc]

    cmp eax, VINF_HGCM_ASYNC_EXECUTE
    je .async_ok

    test eax, eax
    js .error

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] MSG_OLD_GET_WAIT completed sync (rc=0x%x)\n", eax
    mov dword [clip_state.listen_state], CLIP_LISTEN_SUBMITTED
    xor eax, eax
    ret

.async_ok:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] MSG_OLD_GET_WAIT submitted (async)\n"
    mov dword [clip_state.listen_state], CLIP_LISTEN_SUBMITTED
    xor eax, eax
    ret

.error:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] MSG_OLD_GET_WAIT submit failed: rc=0x%x\n", eax
    mov dword [clip_state.listen_state], CLIP_LISTEN_IDLE
    ret

.bad_ptr:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Listener packet not allocated!\n"
    mov eax, VERR_INVALID_POINTER
    ret
endp

; clipboard_listener_check - Проверить завершение async запроса
proc clipboard_listener_check uses ebx edx edi
    mov edi, [clip_state.listen_pkt_virt]

    mfence

    mov eax, [edi + HGCM_HEADER.flags]
    test eax, VBOX_HGCM_REQ_DONE
    jz .not_done

    mfence

    mov eax, [edi + HGCM_HEADER.header.rc]
    test eax, eax
    js .transport_error

    mov eax, [edi + HGCM_HEADER.result]
    test eax, eax
    js .service_error

    mov eax, dword [edi + CLIP_LISTEN_PARM0 + HGCM_PARM.u.value32]
    mov edx, dword [edi + CLIP_LISTEN_PARM1 + HGCM_PARM.u.value32]

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Got message: type=%d, formats=0x%x\n", eax, edx

    push eax edx
    stdcall clipboard_listener_dispatch, eax, edx
    pop edx eax

    mov dword [clip_state.listen_state], CLIP_LISTEN_IDLE
    mov dword [clip_state.error_count], 0
    mov eax, 1
    ret

.transport_error:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Listener transport error: rc=0x%x\n", eax
    jmp .handle_error

.service_error:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Listener service error: result=0x%x\n", eax

.handle_error:
    mov dword [clip_state.listen_state], CLIP_LISTEN_IDLE
    inc dword [clip_state.error_count]
    mov eax, 1
    ret

.not_done:
    xor eax, eax
    ret
endp

; clipboard_listener_dispatch - Обработать сообщение хоста
proc clipboard_listener_dispatch stdcall, msg_type:dword, formats:dword

    mov eax, [msg_type]

    cmp eax, VBOX_SHCL_HOST_MSG_FORMATS_REPORT
    je .formats_report

    cmp eax, VBOX_SHCL_HOST_MSG_READ_DATA
    je .read_data

    cmp eax, VBOX_SHCL_HOST_MSG_QUIT
    je .quit

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Unknown msg_type=%d\n", eax
    ret

.formats_report:
    ; Хост сообщает что у него новые данные в клипборде
    mov eax, [formats]
    mov [clip_state.formats_host], eax
    mov dword [clip_host_new], 1
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Host formats: 0x%x (flagged for app)\n", eax
    ret

.read_data:
    ; Хост хочет прочитать данные гостя - отправляем буферизованные
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Host requests READ_DATA (formats=0x%x, buf=%d bytes)\n", \
        [formats], [clip_guest_buf_size]

    cmp dword [clip_guest_buf_ptr], 0
    je .no_guest_data

    stdcall clipboard_respond_read_data
    ret

.no_guest_data:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] READ_DATA: no guest data buffered!\n"
    ret

.quit:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Host sent QUIT\n"
    mov dword [clip_state.connected], 0
    ret
endp

; clipboard_respond_read_data - Отправить буферизованные данные хосту
proc clipboard_respond_read_data stdcall uses ebx ecx edx esi edi
locals
    parms rb sizeof.HGCM_PARM * 2
endl

    ; parm[0]: format (32BIT, IN)
    lea edi, [parms]
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_32BIT
    mov eax, [clip_guest_buf_fmt]
    mov dword [edi + HGCM_PARM.u.value32], eax
    mov dword [edi + HGCM_PARM.u.value32 + 4], 0

    ; parm[1]: data (LINADDR_IN)
    add edi, sizeof.HGCM_PARM
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_LINADDR_IN
    mov eax, [clip_guest_buf_size]
    mov dword [edi + HGCM_PARM.u.LinAddr.size], eax
    mov eax, [clip_guest_buf_ptr]
    mov dword [edi + HGCM_PARM.u.LinAddr.offset], eax

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Sending %d bytes to host (fmt=0x%x)\n", \
        [clip_guest_buf_size], [clip_guest_buf_fmt]

    lea eax, [parms]
    stdcall hgcm_call32_pagelist, [clip_state.client_id], \
        VBOX_SHCL_GUEST_FN_DATA_WRITE, eax, VBOX_SHCL_CPARMS_DATA_WRITE_OLD

    test eax, eax
    jnz .error

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Guest data sent to host OK\n"
    ret

.error:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] DATA_WRITE FAILED: 0x%x\n", eax
    ret
endp

; clipboard_report_formats - Сообщить хосту о форматах гостевого clipboard
proc clipboard_report_formats stdcall uses ebx ecx edx esi edi, formats:dword
locals
    parms rb sizeof.HGCM_PARM
endl
    lea edi, [parms]
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_32BIT
    mov eax, [formats]
    mov dword [edi + HGCM_PARM.u.value32], eax
    mov dword [edi + HGCM_PARM.u.value32 + 4], 0

    lea eax, [parms]
    stdcall hgcm_call32_pagelist, [clip_state.client_id], \
        VBOX_SHCL_GUEST_FN_REPORT_FORMATS, eax, VBOX_SHCL_CPARMS_REPORT_FORMATS

    test eax, eax
    jnz .error

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Reported formats 0x%x to host\n", [formats]
    ret
.error:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Report formats FAILED: 0x%x\n", eax
    ret
endp

; clip_ioctl_status - IOCTL 10: Статус clipboard
proc clip_ioctl_status stdcall uses ebx, ioctl_ptr:dword
    mov ebx, [ioctl_ptr]
    cmp [ebx + IOCTL.out_size], 12
    jb .fail

    mov eax, [ebx + IOCTL.output]

    mov ecx, [clip_state.connected]
    mov [eax], ecx

    mov ecx, [clip_state.formats_host]
    mov [eax + 4], ecx

    mov ecx, [clip_host_new]
    mov [eax + 8], ecx

    xor eax, eax
    ret

.fail:
    or eax, -1
    ret
endp

; clip_ioctl_read - IOCTL 11: Прочитать clipboard хоста
proc clip_ioctl_read stdcall uses ebx ecx edx esi edi, ioctl_ptr:dword
locals
    parms       rb sizeof.HGCM_PARM * 3
    kern_buf    dd ?
    kern_size   dd ?
    req_format  dd ?
endl
    mov ebx, [ioctl_ptr]

    ; Validate input/output
    cmp [ebx + IOCTL.inp_size], 4
    jb .fail
    cmp [ebx + IOCTL.out_size], 4
    jb .fail
    cmp dword [clip_state.connected], 0
    je .fail

    ; Сбросить host_new СРАЗУ - чтобы при ошибке HGCM приложение
    ; не повторяло CLIP_READ бесконечно (retry storm).
    ; Новое изменение хоста снова выставит host_new=1 через listener.
    mov dword [clip_host_new], 0

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] CLIP_READ: out_size=%d\n", [ebx + IOCTL.out_size]

    ; Get requested format
    mov eax, [ebx + IOCTL.input]
    mov eax, [eax]
    mov [req_format], eax

    ; Calculate kernel buffer size: max(out_size - 4, CLIP_INITIAL_BUF_SIZE)
    mov ecx, [ebx + IOCTL.out_size]
    sub ecx, 4
    cmp ecx, CLIP_INITIAL_BUF_SIZE
    jae .size_ok
    mov ecx, CLIP_INITIAL_BUF_SIZE
.size_ok:
    ; Round up to page
    add ecx, (PAGE_SIZE - 1)
    and ecx, PAGE_BASE_MASK
    mov [kern_size], ecx

    ; Allocate kernel buffer
    invoke KernelAlloc, ecx
    test eax, eax
    jz .no_mem
    mov [kern_buf], eax

.do_read:
    ; --- Заполнить HGCM DATA_READ параметры ---
    lea edi, [parms]

    ; parm[0]: format (32BIT, IN)
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_32BIT
    mov eax, [req_format]
    mov dword [edi + HGCM_PARM.u.value32], eax
    mov dword [edi + HGCM_PARM.u.value32 + 4], 0

    ; parm[1]: buffer (LINADDR_OUT)
    add edi, sizeof.HGCM_PARM
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_LINADDR_OUT
    mov eax, [kern_size]
    mov dword [edi + HGCM_PARM.u.LinAddr.size], eax
    mov eax, [kern_buf]
    mov dword [edi + HGCM_PARM.u.LinAddr.offset], eax

    ; parm[2]: size (32BIT, OUT)
    add edi, sizeof.HGCM_PARM
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_32BIT
    mov dword [edi + HGCM_PARM.u.value32], 0
    mov dword [edi + HGCM_PARM.u.value32 + 4], 0

    ; --- Вызвать HGCM DATA_READ ---
    lea eax, [parms]
    stdcall hgcm_call32_pagelist, [clip_state.client_id], \
        VBOX_SHCL_GUEST_FN_DATA_READ, eax, VBOX_SHCL_CPARMS_DATA_READ

    ; Прочитать actual_size из parm[2]
    lea edi, [parms]
    mov ecx, dword [edi + 2 * sizeof.HGCM_PARM + HGCM_PARM.u.value32]

    ; Проверить результат HGCM
    test eax, eax
    jnz .check_overflow

    ; Успех - данные прочитаны
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] CLIP_READ: OK, %d bytes (fmt=0x%x)\n", ecx, [req_format]

    ; Записать actual_size в output[0]
    mov ebx, [ioctl_ptr]
    mov edi, [ebx + IOCTL.output]
    mov [edi], ecx

    ; Хватает ли места в output для данных?
    mov eax, [ebx + IOCTL.out_size]
    sub eax, 4
    cmp eax, ecx
    jb .app_overflow

    ; Скопировать данные из kern_buf в output + 4
    push ecx
    mov esi, [kern_buf]
    add edi, 4
    cld
    rep movsb
    pop ecx

    ; Debug: вывести текст если это UNICODETEXT
    cmp dword [req_format], VBOX_SHCL_FMT_UNICODETEXT
    jne .read_ok
    cmp ecx, 4
    jb .read_ok
    stdcall clipboard_utf16_to_debug, [kern_buf], ecx

.read_ok:
    invoke KernelFree, [kern_buf]
    xor eax, eax           ; success
    ret

.app_overflow:
    ; Буфер приложения мал - actual_size записан, данных нет
    invoke KernelFree, [kern_buf]
    mov eax, 1              ; buffer overflow
    ret

.check_overflow:
    ; HGCM вернул ошибку - если actual_size > kern_size, это overflow
    ; Попробовать с большим буфером
    cmp ecx, [kern_size]
    jbe .hgcm_error         ; не overflow, реальная ошибка

    ; actual_size > kern_size - нужен буфер побольше
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] CLIP_READ: overflow, need %d bytes\n", ecx

    invoke KernelFree, [kern_buf]

    ; Выделить буфер нужного размера (round up to page)
    add ecx, (PAGE_SIZE - 1)
    and ecx, PAGE_BASE_MASK
    mov [kern_size], ecx
    invoke KernelAlloc, ecx
    test eax, eax
    jz .no_mem
    mov [kern_buf], eax

    jmp .do_read            ; retry

.hgcm_error:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] CLIP_READ: HGCM error 0x%x\n", eax
    ; Записать actual_size если возможно
    mov ebx, [ioctl_ptr]
    cmp [ebx + IOCTL.out_size], 4
    jb .hgcm_err_ret
    mov edi, [ebx + IOCTL.output]
    mov [edi], ecx
.hgcm_err_ret:
    invoke KernelFree, [kern_buf]
    or eax, -1
    ret

.no_mem:
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] CLIP_READ: KernelAlloc failed\n"
    or eax, -1
    ret

.fail:
    or eax, -1
    ret
endp

; clip_ioctl_write - IOCTL 12: Записать данные в clipboard хоста
proc clip_ioctl_write stdcall uses ebx ecx edx esi edi, ioctl_ptr:dword
    mov ebx, [ioctl_ptr]

    cmp [ebx + IOCTL.inp_size], 8      ; минимум: dd format + хотя бы 4 байта данных
    jb .fail
    cmp dword [clip_state.connected], 0
    je .fail

    ; Прочитать format и data size
    mov esi, [ebx + IOCTL.input]
    mov ecx, [esi]                      ; format
    mov edx, [ebx + IOCTL.inp_size]
    sub edx, 4                          ; data_size = inp_size - 4

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] CLIP_WRITE: %d bytes, fmt=0x%x\n", edx, ecx

    ; Освободить предыдущий буфер
    cmp dword [clip_guest_buf_ptr], 0
    je .no_old
    push ecx edx esi
    invoke KernelFree, [clip_guest_buf_ptr]
    mov dword [clip_guest_buf_ptr], 0
    pop esi edx ecx
.no_old:

    ; Выделить новый буфер (round up to page, min 4096)
    push ecx edx esi
    mov eax, edx
    add eax, (PAGE_SIZE - 1)
    and eax, PAGE_BASE_MASK
    cmp eax, PAGE_SIZE
    jae .alloc_go
    mov eax, PAGE_SIZE
.alloc_go:
    invoke KernelAlloc, eax
    test eax, eax
    jz .no_mem
    mov [clip_guest_buf_ptr], eax
    pop esi edx ecx

    mov [clip_guest_buf_size], edx
    mov [clip_guest_buf_fmt], ecx

    ; Скопировать данные из input + 4 в ядерный буфер
    add esi, 4                          ; skip format field
    mov edi, [clip_guest_buf_ptr]
    mov ecx, edx
    cld
    rep movsb

    ; Сообщить хосту что у гостя есть данные
    stdcall clipboard_report_formats, [clip_guest_buf_fmt]

    xor eax, eax
    ret

.no_mem:
    pop esi edx ecx
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] CLIP_WRITE: KernelAlloc failed\n"
    or eax, -1
    ret

.fail:
    or eax, -1
    ret
endp

; clipboard_utf16_to_debug - Конвертировать UTF-16LE -> cp866 и вывести
proc clipboard_utf16_to_debug stdcall uses ebx ecx edx esi edi, buf_ptr:dword, buf_size:dword

    mov esi, [buf_ptr]
    mov edi, clip_ascii_buf
    mov ecx, [buf_size]
    shr ecx, 1              ; количество UTF-16 символов (size / 2)

    ; Ограничить до CLIP_DEBUG_MAX_CHARS - 1
    cmp ecx, CLIP_DEBUG_MAX_CHARS - 1
    jbe .len_ok
    mov ecx, CLIP_DEBUG_MAX_CHARS - 1
.len_ok:

    test ecx, ecx
    jz .done_empty

.loop:
    lodsw                    ; ax = UTF-16LE char (si += 2)

    ; Null terminator?
    test ax, ax
    jz .done

    ; --- ASCII range (< 0x80) ---
    cmp ax, 0x80
    jb .ascii

    ; --- Cyrillic: U+0410..U+044F -> cp866 ---
    cmp ax, 0x0410
    jb .check_yo
    cmp ax, 0x0440
    jb .cyr_80              ; U+0410..U+043F -> cp866 0x80..0xAF
    cmp ax, 0x0450
    jb .cyr_e0              ; U+0440..U+044F -> cp866 0xE0..0xEF
    jmp .check_yo

.cyr_80:
    sub ax, 0x0410
    add al, 0x80
    jmp .store

.cyr_e0:
    sub ax, 0x0440
    add al, 0xE0
    jmp .store

.check_yo:
    cmp ax, 0x0401           ; Ё -> cp866 0xF0
    je .yo_upper
    cmp ax, 0x0451           ; ё -> cp866 0xF1
    je .yo_lower

    ; Unknown non-ASCII -> '?'
    mov al, '?'
    jmp .store

.yo_upper:
    mov al, 0xF0
    jmp .store

.yo_lower:
    mov al, 0xF1
    jmp .store

.ascii:
    ; Контрольные символы (< 0x20) кроме \n, \r, \t -> пропускаем
    cmp al, 0x20
    jae .store
    cmp al, 0x0A
    je .store
    cmp al, 0x0D
    je .store
    cmp al, 0x09
    je .store
    jmp .skip

.store:
    stosb
.skip:
    dec ecx
    jnz .loop

.done:
    xor al, al
    stosb

    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Text: '%s'\n", clip_ascii_buf
    ret

.done_empty:
    mov byte [clip_ascii_buf], 0
    DEBUGF __DEBUG_CB__, "[VBoxGuest] [Clipboard] Text: (empty)\n"
    ret
endp
