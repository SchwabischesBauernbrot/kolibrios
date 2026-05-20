; ==========================================
; RSS Feed Parser Tests
;===========================================

; For a given XML node, extracts text content from its
; attributes and appends them to the output buffer
; separated by a newline.
; parameters:
; * eax = XML node pointer
; returned values:
; * eax = preserved XML node pointer
test_extract_attr:
        push    ebp
        mov     ebp, esp
        sub     esp, 4
        mov     dword [ebp-4], eax
        mov     edi, 0
.attr_loop:
        cmp     edi, RSS_ATTR_COUNT
        jge     .end_loop
        mov     eax, [ebp-4]
        mov     ecx, edi
        imul    ecx, sizeof.AXAttribute
        call    test_extract_text
        jz      .skip_w
        call    append_test_buf_len
        mov     edx, newline
        call    append_test_buf_sz
.skip_w:
        inc     edi
        jmp     .attr_loop
.end_loop:
        mov     eax, [ebp-4]
        mov     esp, ebp
        pop     ebp
        ret

;---------------------------------------------------------------------

; Appends a string of a specific length to the output buffer
; and updates the total written byte count.
; parameters:
; * edx = pointer to the source string
; * esi = length of the string to copy
; Note: preserves esi and edi
append_test_buf_len:
        push    edi
        push    esi
        mov     ecx, esi
        mov     esi, edx
        mov     edi, output_buffer
        add     edi, [output_bytes]
        cld
        rep     movsb
        pop     esi
        add     [output_bytes], esi
        pop     edi
        ret

;---------------------------------------------------------------------

; Appends a zero-terminated string to the output buffer
; and updates the total written byte count.
; parameters:
; * edx = pointer to the zero-terminated source string
; Note: preserves esi and edi
append_test_buf_sz:
        push    edi
        push    esi
        mov     esi, edx
        mov     edi, output_buffer
        add     edi, [output_bytes]
        xor     ecx, ecx
.loop:
        lodsb
        test    al, al
        jz     .exit
        stosb
        inc     ecx
        jmp     .loop
.exit:
        add     [output_bytes], ecx
        pop     esi
        pop     edi
        ret

;---------------------------------------------------------------------

; Extracts the memory pointer and length of a specific text
; attribute from a parsed XML node.
; parameters:
; * eax = XML node pointer
; * ecx = attribute offset
; returned values:
; * edx = pointer to the beginning of the string
; * esi = string length
; * zf = set if text attribute is empty, clear otherwise
test_extract_text:
        mov     edx, [eax + AXElement.attributes + ecx + AXAttribute.begin]
        mov     esi, [eax + AXElement.attributes + ecx + AXAttribute.limit]
        sub     esi, edx
        ret
