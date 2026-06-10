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
include "rss_parser.inc"
include "ui.inc"
include "network.inc"
include "strings.inc"
include "errors.inc"
include "config.inc"
include "database.inc"

CLIMAXLEN = 65535

;=====================================================================

START:
        mcall   SF_SET_EVENTS_MASK, EVM_REDRAW + EVM_KEY + EVM_BUTTON + EVM_MOUSE
        mcall   SF_SYS_MISC, SSF_HEAP_INIT

        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     .lib_err

        call    load_ini_configs
        call    load_db

        cmp     byte [cmd_line_params], 0
        jz      .default_url
        cmp     dword [cmd_line_params], 'http'
        jnz     .wrong_params
        mov     eax, cmd_line_params
        jmp     .custom_url

  .default_url:
       mov     eax, rss_http_path
iglobal
rss_http_path   db 'http://feeds.arstechnica.com/arstechnica/index', 0
endg
  .custom_url:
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
        jmp     event_loop


  .lib_err:
        call    lib_err
        mcall   SF_TERMINATE_PROCESS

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
       push     [hscroll.position]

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
       sub      eax, [hscroll.ar_offset]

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
       jnz     .cmp_position
       mov     eax, [hscroll.position]
       add     eax, [hscroll.ar_offset]

  .check_down:
       mov     ebx, [hscroll.max_area]
       sub     ebx, [hscroll.cur_area]
       cmp     eax, ebx
       jl      .position_assignment
       mov     eax, ebx
  .position_assignment:
        mov     [hscroll.position], eax

  .cmp_position:
        pop     eax
        cmp     eax, [hscroll.position]
        jne     ev_redraw
        jmp     event_loop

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
        push    [hscroll.position]

        stdcall [scrollbar_v_mouse], hscroll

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
        imul    ecx, [hscroll.ar_offset]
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

  .cmp_position:
        pop     eax
        cmp     eax, [hscroll.position]
        jne     ev_redraw
        jmp     event_loop

;=====================================================================

parsed_ok       db 0
hscroll scrollbar 20, 0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 50

        align   4
@IMPORT:
        library \
                asmXml,  "xml.obj",     \
                box_lib, "box_lib.obj", \
                lib_http, "http.obj",   \
                libini, "libini.obj",   \
                libio, "libio.obj"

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
                ini.get_int,            'ini_get_int'

         import libio, \
                file.size,              'file_size', \
                file.open,              'file_open', \
                file.read,              'file_read', \
                file.write,             'file_write'

IncludeIGlobals

I_END:
        align   4
cmd_line_params:
        rb      CLIMAXLEN

path    rb      1024

IncludeUGlobals

        rb      4096
STACKTOP:
MEM:
