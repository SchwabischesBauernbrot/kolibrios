; ==========================================
; Error Handler
; ==========================================

; sends a system notification via /sys/@notify
; parameters:
; * eax = pointer to formatted notification string
notify:
        push    eax
        mov     [notify_msg], eax
        mcall   SF_FILE, notify_struct
        cmp     eax, 0
        jl      .notify_err
        pop     eax
        ret

  .notify_err:
        pop     eax
        mov     [status_text], eax
        ret


lib_err:
        mov     eax, msg_lib_err
        call    notify
        ret


mem_err:
        mov     [status_text], msg_mem_err
        ret


parse_err:
        mov     [status_text], msg_parse_err
        ret


network_err:
        cmp     ebx, 1
        je      .net_err
        cmp     ebx, 2
        je      mem_err

        mov     esi, http_err_table

  .search_loop:
        mov     eax, [esi]
        test    eax, eax
        jz      .unknown_err
        test    ebx, eax
        jnz     .found_err
        add     esi, 8
        jmp     .search_loop

  .net_err:
        mov     [status_text], msg_net_err
        ret

  .found_err:
        mov     eax, [esi+4]
        mov     [status_text], eax
        ret

  .unknown_err:
        mov     [status_text], msg_unkn_http_err
        ret


wrong_params:
        mov     [status_text], msg_wrong_params
        ret


feed_alloc_err:
        mov     eax, msg_feed_alloc_err
        call    notify
        ret

;---------------------------------------------------------------------

iglobal
http_err_table:
        dd FLAG_INVALID_HEADER,  msg_err_inv_hdr
        dd FLAG_NO_RAM,          msg_err_no_ram
        dd FLAG_SOCKET_ERROR,    msg_err_socket
        dd FLAG_TIMEOUT_ERROR,   msg_err_timeout
        dd FLAG_TRANSFER_FAILED, msg_err_transfer
        dd FLAG_NEED_MORE_SPACE, msg_err_space
        dd 0, 0

msg_loading             db 'Loading...', 0
status_text             dd msg_loading
msg_mem_err             db 'Error: Memory Allocation Failed', 0
msg_parse_err           db 'Error: XML Parsing Failed', 0
msg_empty_err           db 'No Content Found In The RSS Feed', 0
msg_lib_err             db '"FeedFlow: Library Import Failed" -E', 0
msg_net_err             db 'Error: Network unreachable or invalid URL.', 0
msg_err_inv_hdr         db 'Error: The server returned an invalid HTTP header.', 0
msg_err_no_ram          db 'Error: Insufficient system memory for download.', 0
msg_err_socket          db 'Error: The network socket connection failed.', 0
msg_err_timeout         db 'Error: The server took too long to respond.', 0
msg_err_transfer        db 'Error: Data transfer was interrupted or failed.', 0
msg_err_space           db 'Error: Download buffer needs more space.', 0
msg_unkn_http_err       db 'Error: Unknown HTTP failure.', 0
msg_wrong_params        db 'Error: Parameter must be an http URL.', 0
msg_feed_alloc_err      db '"Feedflow: Due to a memory error some feeds could not be loaded" -E', 0

        align   4
notify_struct:
        dd      SSF_START_APP
        dd      0
notify_msg:
        dd      0
        dd      0
        dd      0
        db      '/sys/@notify', 0
endg
