use32
org     0

db      'MENUET01'
dd      1
dd      START
dd      I_END
dd      MEM
dd      STACKTOP
dd      0, 0

include "../../proc32.inc"
include "../../macros.inc"
include "../../KOSfuncs.inc"
include "../../dll.inc"
include "../../encoding.inc"
include "asm-xml.inc"

RSS_ATTR_COUNT equ 4

@IMPORT:
        library asmXml, "xml.obj"
        import asmXml,  initializeParser,       'ax_initializeParser',      \
                        releaseParser,          'ax_releaseParser',         \
                        parse,                  'ax_parse',                 \
                        initializeClassParser,  'ax_initializeClassParser', \
                        releaseClassParser,     'ax_releaseClassParser',    \
                        classFromElement,       'ax_classFromElement',      \
                        classFromString,        'ax_classFromString'

;---------------------------------------------------------------------

START:
        mcall   SF_SET_EVENTS_MASK, 5
        mcall   SF_SYS_MISC, SSF_HEAP_INIT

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
        cmp     ecx, [schema_ptr]
        mov     byte [ecx + ebx], 0

        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     .lib_error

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
        mov     [status_text], msg_ok
        mov     [parsed_ok], 1
        jmp     event_loop

;---------------------------------------------------------------------

.lib_error:
        mov     [status_text], msg_init_lib_err
        jmp     event_loop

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
        mov     edx, [eax + AXElement.attributes + ecx + AXAttribute.begin]
        mov     esi, [eax + AXElement.attributes + ecx + AXAttribute.limit]
        sub     esi, edx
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
        cinvoke releaseParser, parseContext
        cinvoke releaseClassParser, classContext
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
        mcall   SF_STYLE_SETTINGS, SSF_GET_COLORS, win_cols, sizeof.system_colors
        mcall   , SSF_GET_SKIN_HEIGHT
        mov     ecx, eax
        add     ecx, WIN.Y shl 16 + WIN.H
        mov     edx, [win_cols.work]
        add     edx, 0x34000000
        mcall   SF_CREATE_WINDOW, <WIN.X, WIN.W>, , , , window_title
        mcall   SF_DRAW_TEXT, <20, 40>, 0x80000000, [status_text]
        cmp     [parsed_ok], 1
        jne     .end_draw

         ; climb the parsed tree and extract the text
        mov     eax, [parseContext + AXParseContext.root]
        test    eax, eax
        je      .empty_error

        mov     eax, [eax + AXElement.firstChild]
        test    eax, eax
        je      .empty_error

        xor     dl, dl          ; attribute_printed flag
        add     bx, 20
        push    ebp
        mov     ebp, esp
        sub     esp, 8
.extract_loop:
        mov     dword [ebp-4], eax
        mov     dword [ebp-8], edx
rept RSS_ATTR_COUNT counter
{
        mov     eax, [ebp-4]
        mov     ecx, (counter-1)*sizeof.AXAttribute
        call    extract_text
        jz      .skip#counter
        if counter > 1
                add   bx, 10
                cmp   bx, WIN.H - 20
                jge     .cleanup_stack
        end if
        mcall   SF_DRAW_TEXT, , 0x00000000, ,
        mov     byte [ebp-8], 1   ; set attribute_printed flag
.skip#counter:
}
        mov     eax, [ebp-4]
        mov     edx, [ebp-8]
        mov     ecx, [eax + AXElement.firstChild]
        test    ecx, ecx
        je      .next_sibling
        mov     eax, ecx
        test    dl, dl          ; if no attribute has been printed
        je      .extract_loop
        add     bx, 20
        cmp     bx, WIN.H - 20
        jge     .cleanup_stack
        jmp     .extract_loop

.next_sibling:
        mov     eax, [eax + AXElement.nextSibling]
        test    eax, eax
        je      .cleanup_stack
        add     bx, 20
        cmp     bx, WIN.H - 20
        jge     .cleanup_stack
        jmp     .extract_loop

.cleanup_stack:
        mov     esp, ebp
        pop     ebp
        jmp     .end_draw

.empty_error:
        mcall   SF_DRAW_TEXT, <20, 60>, 0x80000000, [empty_rss]
.end_draw:
        mcall   SF_REDRAW, SSF_END_DRAW
        ret

;---------------------------------------------------------------------

win_cols        system_colors
WIN             RECT 200,200,300,400

window_title       db 'RSS Feed Parser',0
msg_ok             db 'XML Parsed Successfully', 0
msg_mem_err        db 'Error: Memory Allocation Failed', 0
msg_xml_err        db 'Error: Could not load the xml file', 0
msg_schema_err     db 'Error: Could not load the schema file', 0
msg_parse_err      db 'Error: XML Parsing Failed', 0
msg_empty_err      db 'No Content Found In The RSS Feed', 0
msg_init_lib_err   db 'Error: asmXml Initialization Failed', 0
msg_loading        db 'Loading...', 0
status_text             dd      msg_loading
empty_rss               dd      msg_empty_err
schema_class            dd      0
parsed_ok               db      0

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
parseContext:
        rb      sizeof.AXParseContext
classContext:
        rb      sizeof.AXClassContext

        rb      4096
STACKTOP:
MEM:
