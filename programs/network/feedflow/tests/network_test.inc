; ==========================================
; Network Interface Tests
;===========================================

; Validates the downloaded network payload size against local test files.
; parameters:
; * ebx = size of the downloaded buffer
net_payload:
        push    ebx
        mcall   SF_FILE, net_succ_info
        test    eax, eax
        jnz     .file_error
        mov     ecx, dword [net_succ_buff + 32]
        pop     ebx
        cmp     ecx, ebx
        jz      .net_succ
        push    ebx
        mcall   SF_FILE, net_large_info
        test    eax, eax
        jnz     .file_error
        mov     ecx, dword [net_large_buff + 32]
        pop     ebx
        cmp     ecx, ebx
        jz      .net_large
        mov     [status_text], msg_wrong_size
        ret

  .file_error:
        mov     [status_text], msg_file_err
        ret

  .net_succ:
        mov     [status_text], msg_net_succ
        ret

  .net_large:
        mov     [status_text], msg_net_large
        ret

;=====================================================================

iglobal
msg_file_err    db 'Error: Cannot Read Network Files', 0
msg_wrong_size  db 'Error: Buffer Size Does Not Match', 0
msg_net_succ    db 'Test Network Success Passed', 0
msg_net_large   db 'Test Network Large Passed', 0

        align   4
net_succ_info:
        dd      SSF_GET_INFO
        dd      0
        dd      0
        dd      0
        dd      net_succ_buff
        db      '/hd0/1/network_success.txt', 0

        align   4
net_large_info:
        dd      SSF_GET_INFO
        dd      0
        dd      0
        dd      0
        dd      net_large_buff
        db      '/hd0/1/network_large.txt', 0
endg

uglobal
net_succ_buff   rb      40
net_large_buff  rb      40
endg
