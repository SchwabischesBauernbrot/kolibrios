; =============================================================================
; Display Service Structures
; =============================================================================
; VMMDEV_GET_DISPLAY_CHANGE_REQUEST2 and DISPLAY_STATE are defined in
; data/core/structs.inc


struct DISPLAY_STATE
    width           dd ?
    height          dd ?
    bpp             dd ?
    lfb             dd ?
    pitch           dd ?
    refresh_rate    dd ?
    active          dd ?
    pending_change  dd ?
    x               dd ?
    y               dd ?
ends

struct DISPLAY
    x                   dd ?
    y                   dd ?
    width               dd ?
    height              dd ?
    bits_per_pixel      dd ?
    vrefresh            dd ?
    pitch               dd ?
    lfb                 dd ?
ends
