; =============================================================================
; Module      : HGCM Call32 with PageList parameter support
; Purpose     : HGCM calls (CALL32) on top of hgcm_send_request
;               Automatic LINADDR -> PAGE_LIST (type=10) conversion
; File        : hgcm/call.inc
; =============================================================================

; -----------------------------------------------------------------------------
; hgcm_call32_pagelist - HGCM_CALL32 call with auto-pagelist
;
; Input : client_id, function, parms_ptr, parm_count
; Output: eax = 0 success / VERR_*
;
; LINADDR_IN/OUT/INOUT are automatically converted to PAGE_LIST (type=10).
; 32BIT/64BIT are passed as-is.
; After call: OUT/INOUT data is already in guest memory (host wrote directly
; to physical pages). The size field in original parameters is updated.
; -----------------------------------------------------------------------------
proc hgcm_call32_pagelist uses ebx ecx edx esi edi, client_id:dword, function:dword, parms:dword, parm_count:dword
locals
    packet_base     dd ?
    data_tail       dd ?        ; current tail offset (for PageListInfo)
    param_idx       dd ?
    ; Temporary variables for converting one parameter
    conv_cbdata     dd ?        ; buffer size
    conv_vaddr      dd ?        ; virtual address of buffer
    conv_flags      dd ?        ; direction flags
    conv_off_first  dd ?        ; offset in first page
    conv_cpages     dd ?        ; page count
    conv_page_virt  dd ?        ; current page virt addr (for loop)
endl

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] CALL32: client=0x%x fn=%d cnt=%d\n", \
        [client_id], [function], [parm_count]

    ; --- Check: buffer not busy (reentrancy protection) ---
;    lock bts dword [hgcm_pl_busy], 0
;    jc .busy

    ; --- Validation ---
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
    ; 1. HGCM_CALL header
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
    ; 2. Copy parameters from parms[] into packet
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
    ; 3. data_tail = start of PageListInfo area
    ; =================================================================
    mov eax, [parm_count]
    imul eax, sizeof.HGCM_PARM
    add eax, sizeof.HGCM_CALL
    mov [data_tail], eax

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] PageList tail starts at offset %d\n", eax

    ; =================================================================
    ; 4. Convert LINADDR -> PAGE_LIST
    ; =================================================================
    mov dword [param_idx], 0

.convert_loop:
    mov ecx, [param_idx]
    cmp ecx, [parm_count]
    jae .convert_done

    ; esi -> current parameter in packet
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

    ; Not LINADDR - skip
    jmp .next_param

.conv_in:
    mov dword [conv_flags], HGCM_PL_FLAG_IN
    jmp .do_convert
.conv_out:
    mov dword [conv_flags], HGCM_PL_FLAG_OUT
    jmp .do_convert
.conv_inout:
    mov dword [conv_flags], HGCM_PL_FLAG_BOTH

; ---- Convert one parameter to PAGE_LIST ----
; esi = pointer to HGCM_PARM in packet (preserved)
.do_convert:
    ; Save cbData and vaddr to local variables
    mov eax, dword [esi + HGCM_PARM.u.LinAddr.size]
    mov [conv_cbdata], eax
    mov eax, dword [esi + HGCM_PARM.u.LinAddr.offset]
    mov [conv_vaddr], eax

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] parm[%d]: LINADDR->PL vaddr=0x%x cb=%d fl=%d\n", \
        [param_idx], [conv_vaddr], [conv_cbdata], [conv_flags]

    ; --- cbData == 0 -> empty PageList ---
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

    ; --- Check: enough space in tail? ---
    ; Need: HGCM_PLI_APAGES (=8) + conv_cpages * 8
    mov eax, [conv_cpages]
    shl eax, 3                          ; * 8 (size of one RTGCPHYS64)
    add eax, HGCM_PLI_APAGES           ; + 8 (PageListInfo header)
    add eax, [data_tail]
    cmp eax, HGCM_PL_BUF_SIZE
    ja .buffer_overflow

    ; --- Fill HGCMPageListInfo header ---
    ; edi -> PageListInfo in packet tail
    mov edi, [packet_base]
    add edi, [data_tail]

    ; flags (direction)
    mov eax, [conv_flags]
    mov dword [edi + HGCM_PLI_FLAGS], eax

    ; offFirstPage (word) - data offset within first page
    mov eax, [conv_off_first]
    mov word [edi + HGCM_PLI_OFF_FIRST_PAGE], ax

    ; cPages (word)
    mov eax, [conv_cpages]
    mov word [edi + HGCM_PLI_CPAGES], ax

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList]   PLI at +%d: fl=%d offFirst=%d cPages=%d\n", \
        [data_tail], [conv_flags], [conv_off_first], [conv_cpages]

    ; --- Fill aPages[] array with physical addresses ---
    ; Preparation: starting virtual page address
    mov eax, [conv_vaddr]
    and eax, PAGE_BASE_MASK
    mov [conv_page_virt], eax           ; virt base of first page

    xor ecx, ecx                        ; ecx = page index

.page_loop:
    cmp ecx, [conv_cpages]
    jae .pages_done

    ; Get physical address of current page
    ; GetPhysAddr: eax(in) = virt addr, eax(out) = phys addr
    ; Save everything that invoke may clobber
    push ecx esi edi
    mov eax, [conv_page_virt]
    invoke GetPhysAddr
    mov ebx, eax                        ; ebx = phys addr
    pop edi esi ecx

    ; Write aPages[ecx] as RTGCPHYS64 (8 bytes, little-endian)
    mov dword [edi + HGCM_PLI_APAGES + ecx*8],     ebx   ; low 32 bits
    mov dword [edi + HGCM_PLI_APAGES + ecx*8 + 4], 0     ; high 32 bits = 0

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList]   aPages[%d]: virt=0x%x phys=0x%x\n", \
        ecx, [conv_page_virt], ebx

    ; Next page
    add dword [conv_page_virt], PAGE_SIZE
    inc ecx
    jmp .page_loop

.pages_done:
    ; --- Overwrite parameter in packet as PAGE_LIST ---
    ; type = 10 (PAGE_LIST)
    mov dword [esi + HGCM_PARM.type], HGCM_PARM_TYPE_PAGELIST

    ; u[0..3] = cbData
    mov eax, [conv_cbdata]
    mov dword [esi + HGCM_PARM.u], eax

    ; u[4..7] = offset to PageListInfo from packet start
    mov eax, [data_tail]
    mov dword [esi + HGCM_PARM.u + 4], eax

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList]   => type=10 cb=%d offPLI=%d\n", \
        [conv_cbdata], [data_tail]

    ; Advance data_tail: += HGCM_PLI_APAGES + cPages * 8
    mov eax, [conv_cpages]
    shl eax, 3                          ; * 8
    add eax, HGCM_PLI_APAGES           ; + 8 (header)
    add [data_tail], eax

    jmp .next_param

; --- Empty PageList (cbData == 0) ---
; IMPORTANT: VMMDev checks cPages > 0 even when cbData=0!
; Set cPages=1 with a dummy page to pass validation.
; cbData=0 guarantees no data is transferred.
.empty_pagelist:
    ; Check space: 16 bytes (8 header + 8 one dummy page)
    mov eax, [data_tail]
    add eax, HGCM_PLI_APAGES + 8       ; 8 + 8 = 16
    cmp eax, HGCM_PL_BUF_SIZE
    ja .buffer_overflow

    ; Fill PageListInfo with 1 dummy page
    mov edi, [packet_base]
    add edi, [data_tail]
    mov eax, [conv_flags]
    mov dword [edi + HGCM_PLI_FLAGS], eax
    mov word  [edi + HGCM_PLI_OFF_FIRST_PAGE], 0
    mov word  [edi + HGCM_PLI_CPAGES], 1           ; cPages=1 (not 0!)
    mov dword [edi + HGCM_PLI_APAGES], 0           ; dummy phys lo
    mov dword [edi + HGCM_PLI_APAGES + 4], 0       ; dummy phys hi

    ; Write parameter
    mov dword [esi + HGCM_PARM.type], HGCM_PARM_TYPE_PAGELIST
    mov dword [esi + HGCM_PARM.u], 0           ; cbData = 0
    mov eax, [data_tail]
    mov dword [esi + HGCM_PARM.u + 4], eax     ; offset to PLI

    ; data_tail += 16 (8 header + 8 one page)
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
; 5. Update packet size and send
; =================================================================
.convert_done:
    mov edi, [packet_base]
    mov eax, [data_tail]
    mov [edi + VMMDEV_HEADER.size], eax

    DEBUGF __DEBUG_HGCM__, "[VBoxGuest] [HGCM] [PageList] Final packet size: %d bytes\n", eax

    ; Send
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
    ; 6. Copyback - only sizes and scalar parameters
    ;    OUT/INOUT data is already in place in guest memory.
    ; =================================================================
    mov dword [param_idx], 0

.cb_loop:
    mov ecx, [param_idx]
    cmp ecx, [parm_count]
    jae .cb_done

    ; esi -> parameter in packet
    mov esi, [packet_base]
    add esi, sizeof.HGCM_CALL
    mov eax, ecx
    imul eax, sizeof.HGCM_PARM
    add esi, eax

    ; edi -> original parameter in parms[]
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
    ; 32-bit value - copy back
    mov eax, dword [esi + HGCM_PARM.u]
    mov dword [edi + HGCM_PARM.u], eax
    jmp .cb_next

.cb_64bit:
    ; 64-bit value - copy back
    mov eax, dword [esi + HGCM_PARM.u]
    mov dword [edi + HGCM_PARM.u], eax
    mov eax, dword [esi + HGCM_PARM.u + 4]
    mov dword [edi + HGCM_PARM.u + 4], eax
    jmp .cb_next

.cb_pagelist:
    ; For PAGE_LIST: host may have updated cbData (u[0..3]).
    ; Copy updated size to original parameter (LinAddr.size).
    ; Buffer address (LinAddr.offset) does not change.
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
    ; No parameters - size and send as in .convert_done
    jmp .convert_done

endp
