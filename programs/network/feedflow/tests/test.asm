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

include "../../../proc32.inc"
include "../../../macros.inc"
include "../../../KOSfuncs.inc"
include "../../../dll.inc"
include "../../../encoding.inc"
include "../rss_parser.inc"
include "../strings.inc"
include "test_rss_parser.inc"
include "../errors.inc"
include "../network.inc"
include "test_network.inc"

OUTPUT_PATH equ '/hd0/1/output.txt', 0
RSS_ATTR_COUNT = 4

;=====================================================================

START:
        mcall   SF_SYS_MISC, SSF_HEAP_INIT

        mov    [status_text], msg_no_params
        cmp     byte [cmd_line_params], 0
        je      .end

        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     .lib_error

        cmp     dword [cmd_line_params], '/hd0'
        je      .rss_parser
        cmp     dword [cmd_line_params], 'http'
        je      .network
        jmp     .wrong_params

.rss_parser:
        mov     esi, cmd_line_params
        call    populate_file_struct
        call    load_rss_file
        mov     ecx, msg_no_params
        cmp     [status_text], ecx
        jnz     .end

        call    rss_parse
        cmp     eax, 0
        jz      .continue
        cmp     eax, 1
        jz      .parse_error

.network:
        mov     esi, cmd_line_params
        mov     edi, url
        call    copy_sz
        call    download
        test    eax, eax
        jz      .network_err
        call    net_payload
        jmp     .end

.lib_error:
        call    lib_err
        jmp     .end

.parse_error:
        call    parse_err
        jmp     .end

.wrong_params:
        call    wrong_params
        jmp     .end

.network_err:
        call    network_err
        jmp     .end

.continue:
        call    climb_tree
.end:
        cmp     [out_file], 1
        jz      .out_file
        mov     edx, [status_text]
        call    append_test_buf_sz
.out_file:
        mcall   SF_FILE, output_file
        mcall   SF_SYSTEM, SSF_SHUTDOWN, 2

;=====================================================================

msg_no_params      db 'Error: No Parameters Provided', 0

        align   4
output_file:
        dd      SSF_CREATE_FILE
        dd      0
        dd      0
output_bytes:
        dd      0
        dd      output_buffer
        db      OUTPUT_PATH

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

IncludeIGlobals

I_END:

        align   4
cmd_line_params:
        rb      1024
output_buffer:
        rb      1024  ; dimension of the biggest test file
rss_path        rd      1
out_file        rb      1

IncludeUGlobals

        rb      40
STACKTOP:
MEM:
