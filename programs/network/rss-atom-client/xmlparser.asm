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
FONT_WIDTH = 6
LINE_MARGIN = 5
RSS_SCHEMA_PATH equ './rss_schema.xml', 0
RSS_FEED_PATH equ './rss_feed.xml', 0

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
        jmp     redraw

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
        mcall   , SSF_GET_FONT_SIZE
        add     eax, LINE_MARGIN
        mov     dword [line_height], eax
        mcall   SF_STYLE_SETTINGS, SSF_GET_SKIN_HEIGHT
        mov     ecx, eax
        add     ecx, WIN.Y shl 16 + WIN.H
        mov     edx, [win_cols.work]
        add     edx, 0x34000000
        mcall   SF_CREATE_WINDOW, <WIN.X, WIN.W>, , , , window_title
        mcall   SF_DRAW_TEXT, <TEXT.X, TEXT.Y>, 0x80000000, [status_text]
        cmp     [parsed_ok], 1
        jne     .end_draw

        ; compute max_chars
        mov     eax, TEXT.W
        xor     edx, edx
        mov     ecx, FONT_WIDTH
        div     ecx
        mov     [max_chars], eax

         ; climb the parsed tree and extract the text
        mov     eax, [parseContext + AXParseContext.root]
        test    eax, eax
        je      .empty_error

        mov     eax, [eax + AXElement.firstChild]
        test    eax, eax
        je      .empty_error

        mov     ecx, [line_height]
        add     bx, cx
        call    draw_attribute

.loop:
        mov     ecx, [eax + AXElement.firstChild]
        test    ecx, ecx
        je      .next_sibling
        mov     eax, ecx
        jmp     .process_node

.next_sibling:
        mov     eax, [eax + AXElement.nextSibling]
        test    eax, eax
        je      .end_draw

.process_node:
        test    dl, dl          ; if no attribute has been printed
        je      .skip_spacing
        mov     ecx, [line_height]
        add     bx, cx
        cmp     bx, TEXT.H
        jge     .end_draw
.skip_spacing:
        call    draw_attribute
        jmp     .loop

.empty_error:
        mov     eax,[line_height]
        shl     eax, 1
        add     bx, ax
        mcall   SF_DRAW_TEXT, , 0x80000000, [empty_rss]
.end_draw:
        mcall   SF_REDRAW, SSF_END_DRAW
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
extract_text:
        mov     edx, [eax + AXElement.attributes + ecx + AXAttribute.begin]
        mov     esi, [eax + AXElement.attributes + ecx + AXAttribute.limit]
        sub     esi, edx
        ret

;---------------------------------------------------------------------
; Draws text to the screen with horizontal text-wrapping
; and vertical bounds checking.
; parameters:
; * ebx = X*65536+Y, coordinates in the window
; * edx = pointer to the beginning of the string
; * esi = string length
; returned values:
; * ebx = coordinates, Y advanced if wrapping occurred
; Note: edx and esi are consumed during execution
draw_bounded_text:
        cmp     esi, [max_chars]
        jle     .draw
.draw_max_chars:
        push    esi
        mov     esi, [max_chars]
        mcall   SF_DRAW_TEXT, , 0x00000000, ,
        mov     eax, [line_height]
        add     bx, ax
        cmp     bx, TEXT.H
        jge     .stack_cleanup
        add     edx, [max_chars]
        pop     esi
        sub     esi, [max_chars]
        cmp     esi, [max_chars]
        jg      .draw_max_chars
        jmp     .draw

.stack_cleanup:
        pop     esi
        jmp     .end
.draw:
        test    esi, esi
        jz      .end
        mcall   SF_DRAW_TEXT, , 0x00000000, ,
.end:
        ret

;---------------------------------------------------------------------
; Extracts and draws up to RSS_ATTR_COUNT attributes for a given node.
; parameters:
; * eax = XML node pointer
; * ebx = X*65536+Y, coordinates in the window at which start drawing
; returned values:
; * eax = XML node pointer
; * dl = attribute_printed flag
; * ebx = X*65536+Y, with Y coordinate updated
draw_attribute:
        push    ebp
        mov     ebp, esp
        sub     esp, 12
        mov     dword [ebp-4], eax
        mov     dword [ebp-8], 0      ; attribute_printed flag
        mov     dword [ebp-12], 0
.attr_loop:
        mov     edi, [ebp-12]
        cmp     edi, RSS_ATTR_COUNT
        jge     .end_loop

        mov     eax, [ebp-4]
        mov     ecx, edi
        imul    ecx, sizeof.AXAttribute
        call    extract_text
        jz      .skip_attr

        mov     eax, [line_height]
        add     bx, ax
        cmp     bx, TEXT.H
        jge     .end_loop
        call    draw_bounded_text
        mov     byte [ebp-8], 1   ; set attribute_printed flag
.skip_attr:
        inc     dword[ebp-12]
        jmp     .attr_loop
.end_loop:
        mov     eax, [ebp-4]
        mov     dl, [ebp-8]
        mov     esp, ebp
        pop     ebp
        ret

;---------------------------------------------------------------------

win_cols        system_colors
WIN             RECT 200,200,300,400
TEXT            RECT 20,20,260,360

window_title       db 'RSS Feed Parser',0
msg_ok             db 'XML Parsed Successfully', 0
msg_mem_err        db 'Error: Memory Allocation Failed', 0
msg_xml_err        db 'Error: Could not load the xml file', 0
msg_schema_err     db 'Error: Could not load the schema file', 0
msg_parse_err      db 'Error: XML Parsing Failed', 0
msg_empty_err      db 'No Content Found In The RSS Feed', 0
msg_init_lib_err   db 'Error: asmXml Initialization Failed', 0
msg_loading        db 'Loading...', 0
status_text        dd      msg_loading
empty_rss          dd      msg_empty_err
schema_class       dd      0
parsed_ok          db      0
max_chars          dd      0
line_height        dd      0

        align   4
rss_schema:
        dd      0
        dd      0
        dd      0
schema_bytes:
        dd      0
schema_ptr:
        dd      0
        db      RSS_SCHEMA_PATH

        align   4
rss_schema_info:
        dd      5
        dd      0
        dd      0
        dd      0
        dd      schema_info_buffer
        db      RSS_SCHEMA_PATH

        align   4
xml_file:
        dd      0
        dd      0
        dd      0
xml_bytes:
        dd      0
xml_ptr:
        dd      0
        db      RSS_FEED_PATH

        align   4
xml_file_info:
        dd      5
        dd      0
        dd      0
        dd      0
        dd      file_info_buffer
        db      RSS_FEED_PATH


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
