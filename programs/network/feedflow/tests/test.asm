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
include "asm-xml.inc"
include "rss_parser.inc"
include "test_rss_parser.inc"

OUTPUT_PATH equ '/hd0/1/output.txt', 0
RSS_ATTR_COUNT = 4

@IMPORT:
        library \
                asmXml,  "xml.obj"

        import asmXml, \
               initializeParser,       'ax_initializeParser',      \
               releaseParser,          'ax_releaseParser',         \
               parse,                  'ax_parse',                 \
               initializeClassParser,  'ax_initializeClassParser', \
               releaseClassParser,     'ax_releaseClassParser',    \
               classFromElement,       'ax_classFromElement',      \
               classFromString,        'ax_classFromString'

;=====================================================================

START:
        cmp     byte [cmd_line_params], 0
        je      .end

        stdcall dll.Load, @IMPORT
        test    eax, eax
        jnz     .lib_error
        mov     esi, cmd_line_params
        call    rss_parse

        cmp     eax, 0
        jz      .continue
        cmp     eax, 1
        jz      .mem_error
        cmp     eax, 2
        jz      .rss_error
        cmp     eax, 3
        jz      .parse_error

.lib_error:
        mov     [status_text], msg_init_lib_err
        jmp     .end

.mem_error:
        mov     [status_text], msg_mem_err
        jmp     .end

.rss_error:
        mov     [status_text], msg_rss_err
        jmp     .end

.parse_error:
        mov     [status_text], msg_parse_err
        jmp     .end

.continue:
        mov     eax, [parseContext + AXParseContext.root]
        test    eax, eax
        je      .empty_error

        mov     eax, [eax + AXElement.firstChild]
        test    eax, eax
        je      .empty_error
        mov     [test_ok], 1
        call    test_extract_attr
        mov     edx, newline
        push    eax
        call    append_test_buf_sz
        pop     eax

.loop:
        mov     ecx, [eax + AXElement.firstChild]
        test    ecx, ecx
        je      .next_sibling
        mov     eax, ecx
        jmp     .process_node

.next_sibling:
        mov     eax, [eax + AXElement.nextSibling]
        test    eax, eax
        je      .end

.process_node:
        call    test_extract_attr
        mov     edx, newline
        push    eax
        call    append_test_buf_sz
        pop     eax
        jmp     .loop

.empty_error:
        mov     [status_text], msg_empty_err
.end:
        cmp     [test_ok], 1
        jz      .out_file
        mov     edx, [status_text]
        call    append_test_buf_sz
.out_file:
        mcall   SF_FILE, output_file
        mcall   SF_SYSTEM, SSF_SHUTDOWN, 2

;=====================================================================

msg_mem_err        db 'Error: Memory Allocation Failed', 0
msg_rss_err        db 'Error: Could not load the RSS file', 0
msg_parse_err      db 'Error: XML Parsing Failed', 0
msg_empty_err      db 'No Content Found In The RSS Feed', 0
msg_init_lib_err   db 'Error: asmXml Initialization Failed', 0
msg_no_params      db 'Test Error: No Parameters Provided', 0
status_text        dd msg_no_params
newline            db 13, 10, 0

align   4
output_file:
        dd      SSF_CREATE_FILE
        dd      0
        dd      0
output_bytes:
        dd      0
        dd      output_buffer
        db      OUTPUT_PATH

I_END:
        align   4
cmd_line_params:
        rb      1024
output_buffer:
        rb      1024  ; dimension of the biggest test file
rss_path        rd      1
test_ok         rb      1

        rb      4096
STACKTOP:
MEM:
