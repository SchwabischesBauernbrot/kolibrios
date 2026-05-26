use32
org     0

db      'MENUET01'
dd      1
dd      START
dd      I_END
dd      MEM
dd      STACKTOP
dd      cmd_line_params
dd      0

include "../../proc32.inc"
include "../../macros.inc"
include "../../KOSfuncs.inc"
include "../../dll.inc"
include "../../encoding.inc"
include "../../develop/libraries/box_lib/trunk/box_lib.mac"
include "rss_parser.inc"
include "ui.inc"
include "network.inc"
include "strings.inc"
include "errors.inc"

@IMPORT:
        library \
                asmXml,  "xml.obj",     \
                box_lib, "box_lib.obj", \
                lib_http, "http.obj"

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

        import lib_http, \
               HTTP_get,               'get', \
               HTTP_receive,           'receive', \
               HTTP_free,              'free'

;=====================================================================

START:
        mcall   SF_SET_EVENTS_MASK, EVM_REDRAW + EVM_KEY + EVM_BUTTON + EVM_MOUSE
        mcall   SF_SYS_MISC, SSF_HEAP_INIT

        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     .lib_err

        cmp     byte [cmd_line_params], 0
        jz      .default_url
        cmp     dword [cmd_line_params], 'http'
        jnz     .wrong_params
        mov     esi, cmd_line_params
        jmp     .custom_url

.default_url:
        mov     esi, rss_http_path
.custom_url:
        mov     edi, url
        call    copy_sz

        call    download
        test    eax, eax
        jz      .network_err

.parse:
        call    rss_parse
        cmp     eax, 0
        jz      .draw
        cmp     eax, 1
        jz      .parse_err

.draw:
        mov     [parsed_ok], 1
        jmp     ev_redraw


.lib_err:
        call    lib_err
        jmp     event_loop

.network_err:
        call    network_err
        jmp     event_loop

.parse_err:
        call    parse_err
        jmp     event_loop

.wrong_params:
        call    wrong_params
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
        mov     ecx, [rss_ptr]
        test    ecx, ecx
        jz      .schema_free
        mcall   SF_SYS_MISC, SSF_MEM_FREE,
.schema_free:
        mov     ecx, [rss_schema]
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
p_info             process_information

window_title       db 'RSS Feed Parser',0
msg_loading        db 'Loading...', 0
rss_http_path      db 'http://feeds.arstechnica.com/arstechnica/index', 0
status_text        dd      msg_loading

        align   4
hscroll scrollbar SCROLLBAR_SZ, 0, 0, 0, SCROLLBAR_SZ, 0, 0, 0, 0, 0, 0, FORCE

I_END:
        align   4

parsed_ok       rb      1
max_chars       rd      1
line_height     rw      1
draw_enabled    rb      1
cmd_line_params rb      1024

        rb      4096
STACKTOP:
MEM:
