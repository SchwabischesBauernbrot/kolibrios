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

;---------------------------------------------------------------------

; Initializes the file structures required for reading the RSS feed.
; parameters:
; * esi = pointer to the RSS feed file path
; Note: esi is preserved
populate_file_struct:
        mov     dword [rss_file], SSF_READ_FILE
        mov     dword [rss_file_info], SSF_GET_INFO
        mov     dword [file_info_buf], rss_info_buffer
        push    esi
        mov     edi, rss_file_path
        call    copy_sz
        pop     esi
        push    esi
        mov     edi, rss_info_path
        call    copy_sz
        pop     esi
        ret

;---------------------------------------------------------------------

; Reads a local RSS feed file from the disk into a dynamically
; allocated memory buffer and null-terminates it.
; returned values:
; * eax = pointer to the allocated memory buffer containing the file data
; * ebx = size of the loaded file in bytes
load_rss_file:
        mcall   SF_FILE, rss_file_info
        test    eax, eax
        jnz     .rss_error
        mov     ecx, [rss_info_buffer + 32]
        mov     [rss_file_bytes], ecx
        inc     ecx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC,
        test    eax, eax
        jz      .mem_error
        mov     [rss_file_ptr], eax

        mcall   SF_FILE, rss_file
        test    eax, eax
        jnz     .rss_error
        cmp     ebx, [rss_bytes]
        jnz     .rss_error
        mov     ecx, [rss_ptr]
        mov     byte [ecx + ebx], 0

        mov     eax, [rss_file_ptr]
        mov     ebx, [rss_file_bytes]
        ret

.mem_error:
        mov     [status_text], msg_mem_err
        ret

.rss_error:
        mov     [status_text], msg_rss_err
        ret

;---------------------------------------------------------------------

; Traverses the parsed XML memory tree to extract attributes from
; each node and appends them to the test output buffer.
climb_tree:
        mov     eax, [parseContext + AXParseContext.root]
        test    eax, eax
        je      .empty_error

        mov     eax, [eax + AXElement.firstChild]
        test    eax, eax
        je      .empty_error
        mov     [test_ok], 1
        call    test_extract_attr
        mov     edx, newline
        push    eax
        call    append_test_buf_sz
        pop     eax

.loop:
        mov     ecx, [eax + AXElement.firstChild]
        test    ecx, ecx
        je      .next_sibling
        mov     eax, ecx
        jmp     .process_node

.next_sibling:
        mov     eax, [eax + AXElement.nextSibling]
        test    eax, eax
        je      .end

.process_node:
        call    test_extract_attr
        mov     edx, newline
        push    eax
        call    append_test_buf_sz
        pop     eax
        jmp     .loop

.empty_error:
        mov     [status_text], msg_empty_err
.end:
        ret

;=====================================================================

msg_mem_err        db 'Error: Memory Allocation Failed', 0
msg_rss_err        db 'Error: Could not load the RSS file', 0
msg_empty_err      db 'No Content Found In The RSS Feed', 0
newline            db 13, 10, 0
rss_info_buffer:
        rb      40

rss_file:
        rd      1 ; SSF_READ_FILE
        rd      2
rss_file_bytes:
        rd      1
rss_file_ptr:
        rd      1
rss_file_path:
        rb      1024 ; rss_path

rss_file_info:
        rd      1 ; SSF_GET_INFO
        rd      3
file_info_buf:
        rd      1 ; rss_info_buffer
rss_info_path:
        rb      1024 ; rss_path
