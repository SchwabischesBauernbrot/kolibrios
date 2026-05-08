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
include "parser.inc"
include "ui.inc"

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

;=====================================================================

START:
        mcall   SF_SET_EVENTS_MASK, EVM_REDRAW + EVM_KEY + EVM_BUTTON + EVM_MOUSE
        mcall   SF_SYS_MISC, SSF_HEAP_INIT

        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     .lib_error

        call    load_and_parse
        jmp     ev_redraw

.lib_error:
        mov     [status_text], msg_init_lib_err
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

;=====================================================================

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
draw_enabled       db      0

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
