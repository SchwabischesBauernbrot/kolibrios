use32
org     0

db      'MENUET01'
dd      1
dd      START
dd      I_END
dd      MEM
dd      STACKTOP
dd      cmd_line_params
dd      path

include "../../proc32.inc"
include "../../macros.inc"
include "../../KOSfuncs.inc"
include "../../dll.inc"
include "../../encoding.inc"
include "../../develop/libraries/box_lib/trunk/box_lib.mac"
include "ini_loader.inc"
include "rss_parser.inc"
include "ui.inc"
include "network.inc"
include "strings.inc"
include "errors.inc"

CLIMAXLEN = 65535
PATHMAXLEN = 1024

;=====================================================================

START:
        mcall   SF_SET_EVENTS_MASK, EVM_REDRAW + EVM_KEY + EVM_BUTTON + EVM_MOUSE
        mcall   SF_SYS_MISC, SSF_HEAP_INIT

        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     .lib_err

        call    load_prefs

        mov     eax, [BUTTON.width]
        mov     ebx, [text_x]
        shl     ebx, 1
        sub     eax, ebx
        xor     edx, edx
        mov     ecx, FONT_WIDTH
        div     ecx
        mov     [title_max_len], eax
        call    load_feeds
        jmp     event_loop


  .lib_err:
        call    lib_err
        mcall   SF_TERMINATE_PROCESS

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
       push     [vscroll.position]

       mcall    SF_GET_KEY
       cmp      ah, 184    ; PgUp
       jnz      .up
       mov      eax, [vscroll.position]
       sub      eax, [vscroll.cur_area]
       jmp      .check_up
  .up:
       cmp      ah, 178    ; Up
       jnz      .pg_down
       mov      eax, [vscroll.position]
       sub      eax, [vscroll.ar_offset]

  .check_up:
       cmp      eax, 0
       jg       .position_assignment
       xor      eax, eax
       jmp      .position_assignment

  .pg_down:
       cmp     ah, 183     ; PgDown
       jnz     .down
       mov     eax, [vscroll.position]
       add     eax, [vscroll.cur_area]
       jmp     .check_down

  .down:
       cmp     ah, 177     ; Down
       jnz     .cmp_position
       mov     eax, [vscroll.position]
       add     eax, [vscroll.ar_offset]

  .check_down:
       mov     ebx, [vscroll.max_area]
       sub     ebx, [vscroll.cur_area]
       cmp     eax, ebx
       jl      .position_assignment
       mov     eax, ebx
  .position_assignment:
        mov     [vscroll.position], eax

  .cmp_position:
        pop     eax
        cmp     eax, [vscroll.position]
        jne     ev_redraw
        jmp     event_loop

;---------------------------------------------------------------------

ev_button:
        mcall   SF_GET_BUTTON
        shr     eax, 8
        cmp     eax, 1
        je      .free_and_terminate

        cmp     eax, BUTTON_BASE_ID
        jl      event_loop
        push    eax
        mov     [pane_state], 1
        call    draw_window
        pop     eax
        mov     [pane_state], 2
        sub     eax, BUTTON_BASE_ID
        mov     ebx, [feed_array]
        add     ebx, eax
        mov     eax, [ebx + FEED.url_ptr]
        test    eax, eax

        call    download
        test    eax, eax
        jz      .network_err

        call    rss_parse
        cmp     eax, 0
        jz      .draw
        cmp     eax, 1
        jz      .parse_err

  .draw:
        mov     [vscroll.position], 0
        call    draw_window
        jmp     event_loop


  .network_err:
        mov     [err_flag], 1
        call    network_err
        call    draw_window
        jmp     event_loop

  .parse_err:
        mov     [err_flag], 1
        call    parse_err
        call    draw_window
        jmp     event_loop


  .free_and_terminate:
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
        push    [vscroll.position]

        stdcall [scrollbar_v_mouse], vscroll

        mcall   SF_MOUSE_GET, SSF_BUTTON_EXT
        test    eax, eax
        jz      .scroll_wheel
        jmp     .cmp_position

  .scroll_wheel:
        mcall   SF_MOUSE_GET, SSF_SCROLL_DATA
        test    ax, ax
        jz      .cmp_position
        movsx   ecx, ax

        mcall   SF_KEYBOARD, SSF_GET_CONTROL_KEYS
        test    eax, 11b       ; check left and right shift
        jnz     .cmp_position

        ; position = max(min(position + force * wheel, max_area - cur_area), 0)
        imul    ecx, [vscroll.ar_offset]
        add     ecx, [vscroll.position]
        mov     eax, [vscroll.max_area]
        sub     eax, [vscroll.cur_area]
        cmp     ecx, eax
        jl      .max
        mov     ecx, eax
  .max:
        cmp     ecx, 0
        jg      .position_assignment
        xor     ecx, ecx
  .position_assignment:
        mov     [vscroll.position], ecx

  .cmp_position:
        pop     eax
        cmp     eax, [vscroll.position]
        jne     ev_redraw
        jmp     event_loop

;=====================================================================

pane_state      db 00
err_flag        db 0
vscroll scrollbar 20, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 50

        align   4
@IMPORT:
        library \
                asmXml,  "xml.obj",     \
                box_lib, "box_lib.obj", \
                lib_http, "http.obj",   \
                libini, "libini.obj"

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

         import libini, \
                ini.get_int,            'ini_get_int', \
                ini.get_str,            'ini_get_str', \
                ini.enum_sections,      'ini_enum_sections', \
                ini.enum_keys,          'ini_enum_keys'


IncludeIGlobals

I_END:
        align   4
cmd_line_params:
        rb      CLIMAXLEN

path    rb      PATHMAXLEN

IncludeUGlobals

        rb      4096
STACKTOP:
MEM:
