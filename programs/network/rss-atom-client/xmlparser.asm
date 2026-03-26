use32
org     0

db      'MENUET01'
dd      1
dd      START
dd      I_END
dd      MEM
dd      STACKTOP
dd      0, 0

include "../../macros.inc"
include "../../KOSfuncs.inc"
include "./asm-xml.asm"

TITLE        =  0
LINK         =  8
DESC         =  16
LANG_OR_PUB  =  24

;---------------------------------------------------------------------

START:
        mcall   SF_SET_EVENTS_MASK, 5
        mcall   SF_SYS_MISC, SSF_HEAP_INIT

        ; load rss feed file
        mcall   SF_FILE, xml_file_info
        cmp     eax, 0
        jne     .xml_error
        mov     ecx, [file_info_buffer + 32]
        mov     [xml_bytes], ecx
        inc     ecx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC,
        cmp     eax, 0
        je      .mem_error
        mov     [xml_ptr], eax

        mcall   SF_FILE, xml_file
        cmp     eax, 0
        jne     .xml_error
        cmp     ebx, [xml_bytes]
        jne     .xml_error
        mov     ecx, [xml_ptr]
        mov     byte [ecx + ebx], 0

        ; load rss schema
        mcall   SF_FILE, rss_schema_info
        cmp     eax, 0
        jne     .schema_error
        mov     ecx, [schema_info_buffer + 32]
        mov     [schema_bytes], ecx
        inc     ecx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC,
        cmp     eax, 0
        je      .mem_error
        mov     [schema_ptr], eax
        mcall   SF_FILE, rss_schema
        cmp     eax, 0
        jne     .schema_error
        cmp     ebx, [schema_bytes]
        jne     .schema_error
        cmp     ecx, [schema_ptr]
        mov     byte [ecx + ebx], 0

        ; initialize asm-xml
        mov     eax, mem_alloc
        mov     ebx, mem_free
        call    initialize

        ; build custom rss schema
        mov     ebp, class_context
        call    initializeClassParser
        jnz     .parse_error

        mov     ebp, class_context
        mov     esi, [schema_ptr]
        call    classFromString
        jnz     .parse_error
        mov     eax, [class_context + CreateClassContext.rootClass]
        mov     [schema_class], eax

        ; parse
        mov     ebp, parse_context
        mov     ecx, 4096
        call    initializeParser
        jnz     .parse_error

        mov     edx, [schema_class]
        mov     esi, [xml_ptr]
        mov     edi, 0
        mov     ebp, parse_context
        call    parse

        jnz     .parse_error
        mov     [status_text], msg_ok

        jmp     event_loop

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

;---------------------------------------------------------------------

; parameters:
; * eax = pointer to the xml tag
; * ecx = attribute offset
; returned values:
; * edx = pointer to the beginning of the string
; * esi = string length
extract_text:
        mov     edx, [eax + Element.sizeof + ecx + Attribute.begin]
        mov     esi, [eax + Element.sizeof + ecx + Attribute.limit]
        sub     esi, edx
        ret

;---------------------------------------------------------------------

; parameters:
; * requested size pushed to the stack
; returned values:
; * eax = pointer to the allocated block
; note: follows cdecl because it's what asmXml follows
mem_alloc:
        push    ebx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC, [esp+8]
        pop     ebx
        ret

; parameters:
; * pointer to the memory block pushed to the stack
; returned values:
;  * eax = 1 - success
;  * eax = 0 - failed
mem_free:
        push    ebx
        mcall   SF_SYS_MISC, SSF_MEM_FREE, [esp+8]
        pop     ebx
        ret

;---------------------------------------------------------------------

event_loop:
        mcall   SF_WAIT_EVENT
        cmp     eax, 1
        je      redraw
        cmp     eax, 3
        je      button
        jmp     event_loop

redraw:
        call    draw_window
        jmp     event_loop

button:
        mcall   SF_GET_BUTTON
        cmp     ah, 1
        jne     event_loop
        mov     ecx, [xml_ptr]
        test    ecx, ecx
        jz      .schema_free
        mcall   SF_SYS_MISC, SSF_MEM_FREE,
.schema_free:
        mov     ecx, [schema_ptr]
        test    ecx, ecx
        jz      .terminate
        mcall   SF_SYS_MISC, SSF_MEM_FREE,
.terminate:
        mcall   SF_TERMINATE_PROCESS

;---------------------------------------------------------------------

draw_window:
        mcall   SF_REDRAW, SSF_BEGIN_DRAW
        mcall   SF_CREATE_WINDOW, <200, 300>, <200, 400>, 0x34EEEEEE, 0x80000000, window_title
        mcall   SF_DRAW_TEXT, <20, 40>, 0x80000000, [status_text]
        cmp     [status_text], msg_ok
        jne     .end_draw

         ; climb the parsed tree and extract the text
        mov     eax, [parse_context + ParseContext.root]
        cmp     eax, 0
        je      .empty_error

        mov     eax, [eax + Element.firstChild]
        cmp     eax, 0
        je      .empty_error

        xor     dl, dl          ; attribute_printed flag
        add     bx, 20
.extract_loop:
        push    eax
        push    edx
        mov     ecx, TITLE
        call    extract_text
        jz      .link
        mcall   SF_DRAW_TEXT, , 0x00000000, ,
        mov     byte [esp], 1   ; set attribute_printed flag
.link:
        mov     eax, [esp+4]
        mov     ecx, LINK
        call    extract_text
        jz      .desc
        add     bx, 10
        mcall   SF_DRAW_TEXT, , 0x00000000, ,
        mov     byte [esp], 1
.desc:
        mov     eax, [esp+4]
        mov     ecx, DESC
        call    extract_text
        jz      .lang_or_pub
        add     bx, 10
        mcall   SF_DRAW_TEXT, , 0x00000000, ,
        mov     byte [esp], 1
.lang_or_pub:
        mov     eax, [esp+4]
        mov     ecx, LANG_OR_PUB
        call    extract_text
        jz      .continue
        add     bx, 10
        mcall   SF_DRAW_TEXT, , 0x00000000, ,
        mov     byte [esp], 1

.continue:
        pop     edx
        pop     eax
        mov     ecx, [eax + Element.firstChild]
        cmp     ecx, 0
        je      .next_sibling
        mov     eax, ecx
        cmp     dl, 0           ; if no attribute has been printed
        je      .extract_loop
        add     bx, 20
        jmp     .extract_loop

.next_sibling:
        mov     eax, [eax + Element.nextSibling]
        cmp     eax, 0
        je      .end_draw
        add     bx, 20
        jmp     .extract_loop

.empty_error:
        mcall   SF_DRAW_TEXT, <20, 60>, 0x80000000, [empty_rss]
.end_draw:
        mcall   SF_REDRAW, SSF_END_DRAW
        ret

;---------------------------------------------------------------------

window_title       db 'RSS Feed Parser',0
msg_ok             db 'XML Parsed Successfully', 0
msg_mem_err        db 'Error: Memory Allocation Failed', 0
msg_xml_err        db 'Error: Could not load the xml file', 0
msg_schema_err     db 'Error: Could not load the schema file', 0
msg_parse_err      db 'Error: XML Parsing Failed', 0
msg_empty_err      db 'No Content Found In The RSS Feed', 0
msg_loading        db 'Loading...', 0

status_text             dd      msg_loading
empty_rss               dd      msg_empty_err
schema_class            dd      0

        align   4
rss_schema:
        dd      0
        dd      0
        dd      0
schema_bytes:
        dd      0
schema_ptr:
        dd      0
        db      './rss_schema.xml', 0

        align   4
rss_schema_info:
        dd      5
        dd      0
        dd      0
        dd      0
        dd      schema_info_buffer
        db      './rss_schema.xml', 0

        align   4
xml_file:
        dd      0
        dd      0
        dd      0
xml_bytes:
        dd      0
xml_ptr:
        dd      0
        db      './rss_feed.xml', 0

        align   4
xml_file_info:
        dd      5
        dd      0
        dd      0
        dd      0
        dd      file_info_buffer
        db      './rss_feed.xml', 0


I_END:
        align   4

file_info_buffer:
        rb      40
schema_info_buffer:
        rb      40
parse_context:
        rb      ParseContext.sizeof
class_context:
        rb      CreateClassContext.sizeof

        rb      4096
STACKTOP:
MEM:
