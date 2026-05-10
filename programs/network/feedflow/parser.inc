; ==========================================
; RSS Feed Parser
;==========================================

; Reads the RSS feed and schema files from disk, allocates memory
; to store them, and parses the XML data into a memory tree.
; Sets [parsed_ok] to 1 on success.
load_and_parse:
        ; load rss feed file
        mcall   SF_FILE, xml_file_info
        test    eax, eax
        jnz     .xml_error
        mov     ecx, [file_info_buffer + 32]
        mov     [xml_bytes], ecx
        inc     ecx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC,
        test    eax, eax
        jz      .mem_error
        mov     [xml_ptr], eax

        mcall   SF_FILE, xml_file
        test    eax, eax
        jnz     .xml_error
        cmp     ebx, [xml_bytes]
        jnz     .xml_error
        mov     ecx, [xml_ptr]
        mov     byte [ecx + ebx], 0

        ; load rss schema
        mcall   SF_FILE, rss_schema_info
        test    eax, eax
        jnz     .schema_error
        mov     ecx, [schema_info_buffer + 32]
        mov     [schema_bytes], ecx
        inc     ecx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC,
        test    eax, eax
        jz      .mem_error
        mov     [schema_ptr], eax
        mcall   SF_FILE, rss_schema
        test    eax, eax
        jnz     .schema_error
        cmp     ebx, [schema_bytes]
        jnz     .schema_error
        mov     ecx, [schema_ptr]
        mov     byte [ecx + ebx], 0

        ; build custom rss schema
        cinvoke initializeClassParser, classContext
        test    eax, eax
        jnz     .parse_error

        cinvoke classFromString, [schema_ptr], classContext
        test    eax, eax
        jz     .parse_error
        mov     eax, [classContext + AXClassContext.rootClass]
        mov     [schema_class], eax

        ; parse
        mov     ecx, [xml_bytes]
        shr     ecx, 1             ; ideal value of the chunk size is 50% of the source XML to process.
        cinvoke initializeParser, parseContext, ecx
        test    eax, eax
        jnz     .parse_error
        cinvoke parse, parseContext, [xml_ptr], [schema_class], 0
        test    eax, eax
        jz     .parse_error
        mov     [parsed_ok], 1
        ret

;---------------------------------------------------------------------

.mem_error:
        mov     [status_text], msg_mem_err
        jmp      event_loop

.xml_error:
        mov     [status_text], msg_xml_err
        jmp      event_loop

.schema_error:
        mov     [status_text], msg_schema_err
        jmp      event_loop

.parse_error:
        mov     [status_text], msg_parse_err
        jmp     event_loop
