; =============================================================================
; Module      : HGCM Params
; Purpose     : HGCM_PARM parameter construction
; File        : hgcm/params.inc
; Version     : 1.1
; Date        : 2025.01.15
; =============================================================================

; hgcm_param_32 - fill 32-bit parameter
;
; Input : p - pointer to HGCM_PARM, value - value
proc hgcm_param_32 uses edi, p:dword, value:dword
    mov edi, [p]
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_32BIT
    mov eax, [value]
    mov dword [edi + HGCM_PARM.u.value32], eax
    ret
endp

; -----------------------------------------------------------------------------
; hgcm_param_64 - fill 64-bit parameter
;
; Input : p - pointer to HGCM_PARM, lo/hi - low/high part
; -----------------------------------------------------------------------------
proc hgcm_param_64 uses edi, p:dword, lo:dword, hi:dword
    mov edi, [p]
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_64BIT
    mov eax, [lo]
    mov dword [edi + HGCM_PARM.u.value64_lo], eax
    mov eax, [hi]
    mov dword [edi + HGCM_PARM.u.value64_hi], eax
    ret
endp

; -----------------------------------------------------------------------------
; hgcm_param_linaddr_in - linear buffer IN (guest -> host)
;
; Input : p - pointer to HGCM_PARM, addr - buffer address, size - size
; -----------------------------------------------------------------------------
proc hgcm_param_linaddr_in uses edi, p:dword, addr:dword, size:dword
    mov edi, [p]
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_LINADDR_IN
    mov eax, [size]
    mov dword [edi + HGCM_PARM.u.LinAddr.size], eax
    mov eax, [addr]
    mov dword [edi + HGCM_PARM.u.LinAddr.offset], eax
    ret
endp

; -----------------------------------------------------------------------------
; hgcm_param_linaddr_out - linear buffer OUT (host -> guest)
;
; Input : p - pointer to HGCM_PARM, addr - buffer address, size - size
; -----------------------------------------------------------------------------
proc hgcm_param_linaddr_out uses edi, p:dword, addr:dword, size:dword
    mov edi, [p]
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_LINADDR_OUT
    mov eax, [size]
    mov dword [edi + HGCM_PARM.u.LinAddr.size], eax
    mov eax, [addr]
    mov dword [edi + HGCM_PARM.u.LinAddr.offset], eax
    ret
endp

; -----------------------------------------------------------------------------
; hgcm_param_linaddr_inout - linear buffer INOUT (bidirectional)
;
; Input : p - pointer to HGCM_PARM, addr - buffer address, size - size
; -----------------------------------------------------------------------------
proc hgcm_param_linaddr_inout uses edi, p:dword, addr:dword, size:dword
    mov edi, [p]
    mov dword [edi + HGCM_PARM.type], HGCM_PARM_TYPE_LINADDR_INOUT
    mov eax, [size]
    mov dword [edi + HGCM_PARM.u.LinAddr.size], eax
    mov eax, [addr]
    mov dword [edi + HGCM_PARM.u.LinAddr.offset], eax
    ret
endp
