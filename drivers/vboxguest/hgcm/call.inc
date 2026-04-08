; =============================================================================
; Модуль      : HGCM Call32 с поддержкой PageList параметров
; Назначение  : HGCM вызовы (CALL32) поверх hgcm_send_request
;               Автоматическая конвертация LINADDR -> PAGE_LIST (type=10)
; Файл        : hgcm/call.inc
; =============================================================================

; -----------------------------------------------------------------------------
; hgcm_call32_pagelist - вызов HGCM_CALL32 с auto-pagelist
;
; Вход : client_id, function, parms_ptr, parm_count
; Выход: eax = 0 успех / VERR_*
;
; LINADDR_IN/OUT/INOUT автоматически конвертируются в PAGE_LIST (type=10).
; 32BIT/64BIT передаются как есть.
; После вызова: данные OUT/INOUT уже в памяти гостя (хост писал напрямую
; в физ. страницы). Обновляется поле size в оригинальных параметрах.
; -----------------------------------------------------------------------------
proc hgcm_call32_pagelist uses ebx ecx edx esi edi, client_id:dword, function:dword, parms:dword, parm_count:dword
locals
    packet_base     dd ?
    data_tail       dd ?        ; текущее смещение хвоста (для PageListInfo)
    param_idx       dd ?
    ; Временные переменные для конвертации одного параметра
    conv_cbdata     dd ?        ; размер буфера
    conv_vaddr      dd ?        ; виртуальный адрес буфера
    conv_flags      dd ?        ; флаги направления
    conv_off_first  dd ?        ; смещение в первой странице
    conv_cpages     dd ?        ; количество страниц
    conv_page_virt  dd ?        ; текущий virt addr страницы (для цикла)
endl

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] CALL32: client=0x%x fn=%d cnt=%d\n", \
        [client_id], [function], [parm_count]

    ; --- Проверка: буфер не занят (защита от реентрантности) ---
;    lock bts dword [hgcm_pl_busy], 0
;    jc .busy

    ; --- Проверки ---
    mov eax, [parm_count]
    cmp eax, VMMDEV_MAX_HGCM_PARMS
    jbe .count_ok
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] ERROR: parm_count %d > max %d\n", eax, VMMDEV_MAX_HGCM_PARMS
;    mov dword [hgcm_pl_busy], 0
    mov eax, VERR_INVALID_PARAMETER
    ret
.count_ok:

    mov edi, [vbox_device.hgcm_call_pl_virt]
    test edi, edi
    jz .bad
    mov [packet_base], edi

    ; =================================================================
    ; 1. Заголовок HGCM_CALL
    ; =================================================================
    mov eax, [parm_count]
    imul eax, sizeof.HGCM_PARM
    add eax, sizeof.HGCM_CALL

    hgcm_prepare_header edi, eax, VMMDEV_HGCM_CALL32

    mov eax, [client_id]
    mov [edi + HGCM_CALL.client_id], eax
    mov eax, [function]
    mov [edi + HGCM_CALL.function], eax
    mov eax, [parm_count]
    mov [edi + HGCM_CALL.param_count], eax

    ; =================================================================
    ; 2. Копируем параметры из parms[] в пакет
    ; =================================================================
    mov ecx, [parm_count]
    test ecx, ecx
    jz .send_no_params

    push ecx
    mov esi, [parms]
    lea edi, [edi + sizeof.HGCM_CALL]
    imul ecx, sizeof.HGCM_PARM
    rep movsb
    pop ecx

    ; =================================================================
    ; 3. data_tail = начало области для PageListInfo
    ; =================================================================
    mov eax, [parm_count]
    imul eax, sizeof.HGCM_PARM
    add eax, sizeof.HGCM_CALL
    mov [data_tail], eax

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] PageList tail starts at offset %d\n", eax

    ; =================================================================
    ; 4. Конвертация LINADDR -> PAGE_LIST
    ; =================================================================
    mov dword [param_idx], 0

.convert_loop:
    mov ecx, [param_idx]
    cmp ecx, [parm_count]
    jae .convert_done

    ; esi -> текущий параметр в пакете
    mov esi, [packet_base]
    add esi, sizeof.HGCM_CALL
    mov eax, ecx
    imul eax, sizeof.HGCM_PARM
    add esi, eax

    mov eax, [esi + HGCM_PARM.type]

    cmp eax, HGCM_PARM_TYPE_LINADDR_IN
    je .conv_in
    cmp eax, HGCM_PARM_TYPE_LINADDR_OUT
    je .conv_out
    cmp eax, HGCM_PARM_TYPE_LINADDR_INOUT
    je .conv_inout
    cmp eax, HGCM_PARM_TYPE_LINADDR
    je .conv_inout

    ; Не LINADDR - пропускаем
    jmp .next_param

.conv_in:
    mov dword [conv_flags], HGCM_PL_FLAG_IN
    jmp .do_convert
.conv_out:
    mov dword [conv_flags], HGCM_PL_FLAG_OUT
    jmp .do_convert
.conv_inout:
    mov dword [conv_flags], HGCM_PL_FLAG_BOTH

; ---- Конвертация одного параметра в PAGE_LIST ----
; esi = указатель на HGCM_PARM в пакете (сохраняется)
.do_convert:
    ; Сохраняем cbData и vaddr в локальные переменные
    mov eax, dword [esi + HGCM_PARM.u.LinAddr.size]
    mov [conv_cbdata], eax
    mov eax, dword [esi + HGCM_PARM.u.LinAddr.offset]
    mov [conv_vaddr], eax

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] parm[%d]: LINADDR->PL vaddr=0x%x cb=%d fl=%d\n", \
        [param_idx], [conv_vaddr], [conv_cbdata], [conv_flags]

    ; --- cbData == 0 -> пустой PageList ---
    cmp dword [conv_cbdata], 0
    je .empty_pagelist

    ; --- offFirstPage = vaddr & 0xFFF ---
    mov eax, [conv_vaddr]
    and eax, PAGE_OFFSET_MASK
    mov [conv_off_first], eax

    ; --- cPages = (offFirstPage + cbData + 4095) >> 12 ---
    mov eax, [conv_off_first]
    add eax, [conv_cbdata]
    add eax, PAGE_SIZE - 1
    shr eax, 12
    mov [conv_cpages], eax

    ; --- Проверка: хватает ли места в хвосте? ---
    ; Нужно: HGCM_PLI_APAGES (=8) + conv_cpages * 8
    mov eax, [conv_cpages]
    shl eax, 3                          ; * 8 (размер одного RTGCPHYS64)
    add eax, HGCM_PLI_APAGES           ; + 8 (заголовок PageListInfo)
    add eax, [data_tail]
    cmp eax, HGCM_PL_BUF_SIZE
    ja .buffer_overflow

    ; --- Заполняем заголовок HGCMPageListInfo ---
    ; edi -> PageListInfo в хвосте пакета
    mov edi, [packet_base]
    add edi, [data_tail]

    ; flags (direction)
    mov eax, [conv_flags]
    mov dword [edi + HGCM_PLI_FLAGS], eax

    ; offFirstPage (word) - смещение данных внутри первой страницы
    mov eax, [conv_off_first]
    mov word [edi + HGCM_PLI_OFF_FIRST_PAGE], ax

    ; cPages (word)
    mov eax, [conv_cpages]
    mov word [edi + HGCM_PLI_CPAGES], ax

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList]   PLI at +%d: fl=%d offFirst=%d cPages=%d\n", \
        [data_tail], [conv_flags], [conv_off_first], [conv_cpages]

    ; --- Заполняем массив aPages[] физическими адресами ---
    ; Подготовка: стартовый виртуальный адрес страницы
    mov eax, [conv_vaddr]
    and eax, PAGE_BASE_MASK
    mov [conv_page_virt], eax           ; virt base первой страницы

    xor ecx, ecx                        ; ecx = индекс страницы

.page_loop:
    cmp ecx, [conv_cpages]
    jae .pages_done

    ; Получаем физический адрес текущей страницы
    ; GetPhysAddr: eax(вход) = virt addr, eax(выход) = phys addr
    ; Сохраняем всё, что может быть затёрто invoke
    push ecx esi edi
    mov eax, [conv_page_virt]
    invoke GetPhysAddr
    mov ebx, eax                        ; ebx = phys addr
    pop edi esi ecx

    ; Записываем aPages[ecx] как RTGCPHYS64 (8 байт, little-endian)
    mov dword [edi + HGCM_PLI_APAGES + ecx*8],     ebx   ; low 32 bits
    mov dword [edi + HGCM_PLI_APAGES + ecx*8 + 4], 0     ; high 32 bits = 0

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList]   aPages[%d]: virt=0x%x phys=0x%x\n", \
        ecx, [conv_page_virt], ebx

    ; Следующая страница
    add dword [conv_page_virt], PAGE_SIZE
    inc ecx
    jmp .page_loop

.pages_done:
    ; --- Перезаписываем параметр в пакете как PAGE_LIST ---
    ; type = 10 (PAGE_LIST)
    mov dword [esi + HGCM_PARM.type], HGCM_PARM_TYPE_PAGELIST

    ; u[0..3] = cbData
    mov eax, [conv_cbdata]
    mov dword [esi + HGCM_PARM.u], eax

    ; u[4..7] = смещение к PageListInfo от начала пакета
    mov eax, [data_tail]
    mov dword [esi + HGCM_PARM.u + 4], eax

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList]   => type=10 cb=%d offPLI=%d\n", \
        [conv_cbdata], [data_tail]

    ; Сдвигаем data_tail: += HGCM_PLI_APAGES + cPages * 8
    mov eax, [conv_cpages]
    shl eax, 3                          ; * 8
    add eax, HGCM_PLI_APAGES           ; + 8 (заголовок)
    add [data_tail], eax

    jmp .next_param

; --- Пустой PageList (cbData == 0) ---
; ВАЖНО: VMMDev проверяет cPages > 0 даже при cbData=0!
; Ставим cPages=1 с фиктивной страницей, чтобы пройти валидацию.
; cbData=0 гарантирует что данные не передаются.
.empty_pagelist:
    ; Проверка места: 16 байт (8 заголовок + 8 одна фиктивная страница)
    mov eax, [data_tail]
    add eax, HGCM_PLI_APAGES + 8       ; 8 + 8 = 16
    cmp eax, HGCM_PL_BUF_SIZE
    ja .buffer_overflow

    ; Заполняем PageListInfo с 1 фиктивной страницей
    mov edi, [packet_base]
    add edi, [data_tail]
    mov eax, [conv_flags]
    mov dword [edi + HGCM_PLI_FLAGS], eax
    mov word  [edi + HGCM_PLI_OFF_FIRST_PAGE], 0
    mov word  [edi + HGCM_PLI_CPAGES], 1           ; cPages=1 (не 0!)
    mov dword [edi + HGCM_PLI_APAGES], 0           ; dummy phys lo
    mov dword [edi + HGCM_PLI_APAGES + 4], 0       ; dummy phys hi

    ; Записываем параметр
    mov dword [esi + HGCM_PARM.type], HGCM_PARM_TYPE_PAGELIST
    mov dword [esi + HGCM_PARM.u], 0           ; cbData = 0
    mov eax, [data_tail]
    mov dword [esi + HGCM_PARM.u + 4], eax     ; offset к PLI

    ; data_tail += 16 (8 заголовок + 8 одна страница)
    add dword [data_tail], HGCM_PLI_APAGES + 8

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList]   parm[%d]: empty pagelist (cPages=1 dummy)\n", [param_idx]
    jmp .next_param

.buffer_overflow:
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] ERROR: PageList overflow at param %d\n", [param_idx]
;    mov dword [hgcm_pl_busy], 0
    mov eax, VERR_TOO_MUCH_DATA
    ret

.next_param:
    inc dword [param_idx]
    jmp .convert_loop

; =================================================================
; 5. Обновляем размер пакета и отправляем
; =================================================================
.convert_done:
    mov edi, [packet_base]
    mov eax, [data_tail]
    mov [edi + VMMDEV_HEADER.size], eax

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] Final packet size: %d bytes\n", eax

    ; Отправляем
    stdcall hgcm_send_request, [packet_base]

    ; Debug post-send
    push eax
    mov esi, [packet_base]
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] POST: rc=0x%x result=0x%x\n", \
        [esi + HGCM_HEADER.header.rc], [esi + HGCM_HEADER.result]
    pop eax

    test eax, eax
    jnz .send_failed

    ; =================================================================
    ; 6. Copyback - только размеры и скалярные параметры
    ;    Данные OUT/INOUT уже на месте в памяти гостя.
    ; =================================================================
    mov dword [param_idx], 0

.cb_loop:
    mov ecx, [param_idx]
    cmp ecx, [parm_count]
    jae .cb_done

    ; esi -> параметр в пакете
    mov esi, [packet_base]
    add esi, sizeof.HGCM_CALL
    mov eax, ecx
    imul eax, sizeof.HGCM_PARM
    add esi, eax

    ; edi -> оригинальный параметр в parms[]
    mov edi, [parms]
    add edi, eax

    mov eax, [esi + HGCM_PARM.type]

    cmp eax, HGCM_PARM_TYPE_PAGELIST
    je .cb_pagelist
    cmp eax, HGCM_PARM_TYPE_32BIT
    je .cb_32bit
    cmp eax, HGCM_PARM_TYPE_64BIT
    je .cb_64bit
    jmp .cb_next

.cb_32bit:
    ; 32-bit значение - копируем обратно
    mov eax, dword [esi + HGCM_PARM.u]
    mov dword [edi + HGCM_PARM.u], eax
    jmp .cb_next

.cb_64bit:
    ; 64-bit значение - копируем обратно
    mov eax, dword [esi + HGCM_PARM.u]
    mov dword [edi + HGCM_PARM.u], eax
    mov eax, dword [esi + HGCM_PARM.u + 4]
    mov dword [edi + HGCM_PARM.u + 4], eax
    jmp .cb_next

.cb_pagelist:
    ; Для PAGE_LIST: хост мог обновить cbData (u[0..3]).
    ; Копируем обновлённый размер в оригинальный параметр (LinAddr.size).
    ; Адрес буфера (LinAddr.offset) не меняется.
    mov eax, dword [esi + HGCM_PARM.u]
    mov dword [edi + HGCM_PARM.u.LinAddr.size], eax
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] cb[%d]: size=%d\n", ecx, eax
    jmp .cb_next

.cb_next:
    inc dword [param_idx]
    jmp .cb_loop

.cb_done:
    xor eax, eax
.send_failed:
;    mov dword [hgcm_pl_busy], 0
    ret

.bad:
    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] ERROR: hgcm_call_pl_virt is NULL!\n"
;    mov dword [hgcm_pl_busy], 0
    mov eax, VERR_INVALID_POINTER
    ret

.busy:
    DEBUGF 2, "[VBoxGuest] [HGCM] [PageList] BUSY - reentrancy blocked\n"
    mov eax, VERR_TRY_AGAIN
    ret

.send_no_params:
    ; Без параметров - размер и отправка как в .convert_done
    jmp .convert_done

endp
