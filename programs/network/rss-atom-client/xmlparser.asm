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
include "../../develop/libraries/box_lib/trunk/box_lib.mac"

RSS_ATTR_COUNT equ 4
FONT_WIDTH = 8
LINE_MARGIN = 5
SCROLLBAR_SZ = 20
FORCE = 50
TEXT.X = 20
TEXT.Y = 10
RSS_SCHEMA_PATH equ './rss_schema.xml', 0
RSS_FEED_PATH equ './rss_feed.xml', 0

@IMPORT:
        library \
                asmXml,  "xml.obj",     \
                box_lib, "box_lib.obj"

        import asmXml, \
               initializeParser,       'ax_initializeParser',      \
               releaseParser,          'ax_releaseParser',         \
               parse,                  'ax_parse',                 \
               initializeClassParser,  'ax_initializeClassParser', \
               releaseClassParser,     'ax_releaseClassParser',    \
               classFromElement,       'ax_classFromElement',      \
               classFromString,        'ax_classFromString'
        import box_lib, \
               scrollbar_v_draw,       'scrollbar_v_draw', \
               scrollbar_v_mouse,      'scrollbar_v_mouse'

;---------------------------------------------------------------------

START:
        mcall   SF_SET_EVENTS_MASK, EVM_REDRAW + EVM_KEY + EVM_BUTTON + EVM_MOUSE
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
        mov     [parsed_ok], 1
        jmp     ev_redraw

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
        cmp     eax, EV_REDRAW
        je      ev_redraw
        cmp     eax, EV_KEY
        je      ev_key
        cmp     eax, EV_BUTTON
        je      ev_button
        cmp     eax, EV_MOUSE
        je      ev_mouse
        jmp     event_loop

;---------------------------------------------------------------------

ev_redraw:
        call    draw_window
        jmp     event_loop

;---------------------------------------------------------------------

ev_key:
       mcall    SF_GET_KEY
       cmp      ah, 184    ; PgUp
       jnz      .up
       mov      eax, [hscroll.position]
       sub      eax, [hscroll.cur_area]
       jmp      .check_up
.up:
       cmp      ah, 178    ; Up
       jnz      .pg_down
       mov      eax, [hscroll.position]
       sub      eax, FORCE

.check_up:
       cmp      eax, 0
       jg       .position_assignment
       xor      eax, eax
       jmp      .position_assignment

.pg_down:
       cmp     ah, 183     ; PgDown
       jnz     .down
       mov     eax, [hscroll.position]
       add     eax, [hscroll.cur_area]
       jmp     .check_down

.down:
       cmp     ah, 177     ; Down
       jnz     event_loop
       mov     eax, [hscroll.position]
       add     eax, FORCE

.check_down:
       mov     ebx, [hscroll.max_area]
       sub     ebx, [hscroll.cur_area]
       cmp     eax, ebx
       jl      .position_assignment
       mov     eax, ebx
.position_assignment:
        mov     [hscroll.position], eax
        jmp     ev_redraw

;---------------------------------------------------------------------

ev_button:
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

ev_mouse:
        stdcall [scrollbar_v_mouse], hscroll

        mcall   SF_MOUSE_GET, SSF_BUTTON_EXT
        test    eax, eax
        jz      .scroll_wheel
        jmp     ev_redraw

.scroll_wheel:
        mcall   SF_MOUSE_GET, SSF_SCROLL_DATA
        test    ax, ax
        jz      event_loop
        movsx   ecx, ax

        mcall   SF_KEYBOARD, SSF_GET_CONTROL_KEYS
        test    eax, 11b       ; check left and right shift
        jnz     event_loop

        ; position = max(min(position + force * wheel, max_area - cur_area), 0)
        imul    ecx, FORCE
        add     ecx, [hscroll.position]
        mov     eax, [hscroll.max_area]
        sub     eax, [hscroll.cur_area]
        cmp     ecx, eax
        jl      .max
        mov     ecx, eax
.max:
        cmp     ecx, 0
        jg      .position_assignment
        xor     ecx, ecx
.position_assignment:
        mov     [hscroll.position], ecx
        jmp     ev_redraw

;---------------------------------------------------------------------

draw_window:
        mcall   SF_REDRAW, SSF_BEGIN_DRAW
        mcall   SF_STYLE_SETTINGS, SSF_GET_COLORS, win_cols, sizeof.system_colors
        mcall   , SSF_GET_FONT_SIZE
        add     eax, LINE_MARGIN
        mov     [line_height], ax
        mcall   SF_STYLE_SETTINGS, SSF_GET_SKIN_HEIGHT
        mov     ecx, eax
        mov     eax, [WIN.top]
        shl     eax, 16
        add     eax, [WIN.height]
        add     ecx, eax
        mov     ebx, [WIN.left]
        shl     ebx, 16
        add     ebx, [WIN.width]
        mov     edx, [win_cols.work]
        add     edx, 0x33000000
        mcall   SF_CREATE_WINDOW, , , , , window_title
        cmp     [parsed_ok], 1
        jz      .get_window_size
        mcall   SF_DRAW_TEXT, <TEXT.X, TEXT.Y*2>, 0xB0000000, [status_text]
        jmp    .end_draw

.get_window_size:
        mcall   SF_THREAD_INFO, p_info, -1
        mov     esi,p_info.client_box.left
        mov     edi,WIN
        mov     ecx,4
        cld
        rep     movsd

        mov     [draw_enabled], 0

        mov     eax, [win_cols.work_button]
        mov     [hscroll.bg_color], eax
        mov     eax, [win_cols.work_button_text]
        mov     [hscroll.front_color], eax
        mov     eax, [win_cols.work_graph]
        mov     [hscroll.line_color], eax
        mov     eax, [WIN.width]
        sub     eax, SCROLLBAR_SZ
        mov     [hscroll.x_pos], ax
        mov     eax, [WIN.height]
        mov     [hscroll.y_size], ax
        mov     [hscroll.cur_area], eax
        mov     [hscroll.type], 2
        ; hscroll.position = min(position, max_area - cur_area)
        mov     eax, [hscroll.max_area]
        sub     eax, [hscroll.cur_area]
        jge     .min
        xor     eax, eax ; if max_area < cur_area
.min:
        cmp     [hscroll.position], eax
        jl      .position_ok
        mov     [hscroll.position], eax
.position_ok:

.draw_enabled:
        cmp     [draw_enabled], 0
        jz      .math_pass
        add     bx, [line_height]
        add     bx, TEXT.Y
        mov     word [hscroll.max_area], bx
        mov     dword [hscroll.all_redraw], 1
        stdcall [scrollbar_v_draw], hscroll
.math_pass:
        mov     ebx, (TEXT.X shl 16) + TEXT.Y
        cmp     [draw_enabled], 0
        jz     .compute_max_chars
        sub     bx, word [hscroll.position]

.compute_max_chars:
        mov     eax, [WIN.width]
        sub     eax, TEXT.X*2
        sub     eax, SCROLLBAR_SZ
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
        mov     cx, [line_height]
        add     bx, cx
        cmp     [draw_enabled], 0
        jz      .skip_check
        mov     ecx, [WIN.height]
        sub     ecx, TEXT.Y*2
        cmp     bx, cx
        jge     .end_draw
.skip_check:
.skip_spacing:
        call    draw_attribute
        jmp     .loop

.empty_error:
        mov     ax, [line_height]
        shl     eax, 1
        add     bx, ax
        mcall   SF_DRAW_TEXT, , 0xB0000000, [empty_rss]
.end_draw:
        cmp     [parsed_ok], 0
        jz      .end
        cmp     [draw_enabled], 1
        jz      .end
        mov     byte [draw_enabled], 1
        jmp     .draw_enabled
.end:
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
        cmp     [draw_enabled], 0
        jz      .skip_draw
        cmp     bx, TEXT.Y
        jl      .skip_draw
        mcall   SF_DRAW_TEXT, , 0x30000000, ,
.skip_draw:
        mov     ax, [line_height]
        add     bx, ax
        cmp     [draw_enabled], 0
        jz      .skip_check
        mov     eax, [WIN.height]
        sub     eax, TEXT.Y*2
        cmp     bx, ax
        jge     .stack_cleanup
.skip_check:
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
        cmp     [draw_enabled], 0
        jz      .end
        cmp     bx, TEXT.Y
        jl      .end
        mcall   SF_DRAW_TEXT, , 0x30000000, ,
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

        mov     ax, [line_height]
        add     bx, ax
        cmp     [draw_enabled], 0
        jz      .skip_check
        mov     eax, [WIN.height]
        sub     eax, TEXT.Y*2
        cmp     bx, ax
        jge     .end_loop
.skip_check:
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

win_cols           system_colors
WIN                BOX 200, 200, 300, 400
p_info             process_information

window_title       db 'RSS Feed Parser',0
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
line_height        dw      0
draw_enabled       db      0  ; 0: math pass, 1: draw pass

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

        align   4
hscroll scrollbar SCROLLBAR_SZ, 0, 0, 0, SCROLLBAR_SZ, 0, 0, 0, 0, 0, 0, FORCE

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
