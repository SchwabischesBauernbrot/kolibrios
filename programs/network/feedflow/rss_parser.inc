; ==========================================
; RSS Feed Parser
;===========================================

include "asm-xml.inc"

; Parses XML data from a memory buffer into a tree using a custom schema.
; parameters:
; * eax = pointer to the XML buffer
; * ebx = size of the XML buffer in bytes
; returned values:
; * eax = status code (0 = OK, 1 = Parse error)
rss_parse:
        mov     [rss_ptr], eax
        mov     [rss_bytes], ebx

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

.parse_error:
        mov     eax, 1
        ret

;=====================================================================

iglobal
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
endg

uglobal
schema_class    rd      1
rss_bytes       rd      1
rss_ptr         rd      1
parseContext:
        rb      sizeof.AXParseContext
classContext:
        rb      sizeof.AXClassContext
endg
