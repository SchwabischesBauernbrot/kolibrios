; ==========================================
; RSS Feed Parser
;===========================================

; Reads the RSS feed file from disk, and parses the
; XML data into a memory tree using a custom schema.
; parameters:
; * esi = pointer to the RSS feed file path
; returned values:
; * eax = status code (0 = OK, 1 = Mem error, 2 = File error, 3 = Parse error)
rss_parse:
        call    populate_file_struct
        ; load rss feed file
        mcall   SF_FILE, rss_file_info
        test    eax, eax
        jnz     .rss_error
        mov     ecx, [rss_info_buffer + 32]
        mov     [rss_bytes], ecx
        inc     ecx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC,
        test    eax, eax
        jz      .mem_error
        mov     [rss_ptr], eax

        mcall   SF_FILE, rss_file
        test    eax, eax
        jnz     .rss_error
        cmp     ebx, [rss_bytes]
        jnz     .rss_error
        mov     ecx, [rss_ptr]
        mov     byte [ecx + ebx], 0

        ; build custom rss schema
        cinvoke initializeClassParser, classContext
        test    eax, eax
        jnz     .parse_error

        cinvoke classFromString, rss_schema, classContext
        test    eax, eax
        jz     .parse_error
        mov     eax, [classContext + AXClassContext.rootClass]
        mov     [schema_class], eax

        ; parse
        mov     ecx, [rss_bytes]
        shr     ecx, 1             ; ideal value of the chunk size is 50% of the source XML to process.
        cinvoke initializeParser, parseContext, ecx
        test    eax, eax
        jnz     .parse_error
        cinvoke parse, parseContext, [rss_ptr], [schema_class], 0
        test    eax, eax
        jz      .parse_error
        mov     eax, 0
        ret

.mem_error:
        mov     eax, 1
        ret

.rss_error:
        mov     eax, 2
        ret

.parse_error:
        mov     eax, 3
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

; Copies a zero-terminated string from a source memory address
; to a destination memory address.
; parameters:
; * esi = pointer to the source string
; * edi = pointer to the destination buffer
copy_sz:
@@:
        lodsb
        stosb
        test    al, al
        jnz     @b
        ret

;=====================================================================

rss_schema:
        db '<schema>'
        db   '<document name="rss">'
        db     '<collection name="channel">'
        db       '<text name="title"/>'
        db       '<text name="link"/>'
        db       '<text name="description"/>'
        db       '<text name="language"/>'
        db       '<collection name="item">'
        db         '<text name="title"/>'
        db         '<text name="link"/>'
        db         '<text name="description"/>'
        db         '<text name="pubDate"/>'
        db       '</collection>'
        db     '</collection>'
        db   '</document>'
        db '</schema>', 0

schema_class    rd      1
parseContext:
        rb      sizeof.AXParseContext
classContext:
        rb      sizeof.AXClassContext
rss_info_buffer:
        rb      40

rss_file:
        rd      1 ; SSF_READ_FILE
        rd      2
rss_bytes:
        rd      1
rss_ptr:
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
