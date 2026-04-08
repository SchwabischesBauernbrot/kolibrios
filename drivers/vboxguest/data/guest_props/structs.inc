; =============================================================================
; Guest Properties Structures
; =============================================================================

struct GUEST_PROP_STATE
    client_id       dd ?    ; HGCM client ID
    connected       dd ?    ; 0/1

    ; Dynamically allocated buffers
    enum_buf_ptr    dd ?    ; gp_enum_buf (KernelAlloc 4096)
    name_buf_ptr    dd ?    ; gp_name_buf (part of small_bufs)
    value_buf_ptr   dd ?    ; gp_value_buf
    flags_buf_ptr   dd ?    ; gp_flags_buf
    parms_ptr       dd ?    ; gp_parms
    small_bufs_ptr  dd ?    ; single block (KernelAlloc 4096)
ends
