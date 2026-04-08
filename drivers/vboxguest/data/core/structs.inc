; =============================================================================
; VBoxGuest : Data / VMMDev structures
; Purpose   : VMMDev protocol ABI structures (exact match to VBox headers)
; File      : data/core/structs.inc
; =============================================================================

; =============================================================================
; Base VMMDev request header (VMMDevRequestHeader)
; =============================================================================
struct VMMDEV_HEADER
    size            dd ?    ; 0  - packet size
    version         dd ?    ; 4  - version, = VMMDEV_REQUEST_HEADER_VERSION
    request_type    dd ?    ; 8  - request type
    rc              dd ?    ; 12 - return code
    reserved1       dd ?    ; 16 - IMPORTANT! This field MUST be present, value 0
    f_requestor     dd ?    ; 20 - requestor flags
ends ; Size = 24 BYTES

; =============================================================================
; VMMDevMemory structure v1_04
; =============================================================================
struct VMMDEV_MEMORY
    size             dd ?    ; 0x00 region size (in bytes)
    version          dd ?    ; 0x04 structure version (u32Version)
    have_events      dd ?
;    vb_va_memory     VB_VA_MEMORY
ends

; VBVA memory layout => typedef struct VBVAMEMORY
struct VB_VA_MEMORY
;    fu32_mode_flags       dd ?
;    off32_data            dd ?
;    off32_free            dd ?
;    au8_ring_buffer       dd ? ; VMMDEV_VBVA_RING_BUFFER_SIZE
;    VMMDEVVBVARECORD aRecords[VMMDEV_VBVA_MAX_RECORDS];
;    index_record_first    dd ?
;    index_record_free     dd ?
;    fu32_supported_orders dd?
    ; reserved1        dd ?    ; 0x0C: Reserved
    ; host_features    dd ?    ; 0x10: Host capabilities
    ; guest_features   dd ?    ; 0x14: Guest capabilities
    ; mouse_features   dd ?    ; 0x18: Mouse capabilities
    ; mouse_pos_x      dd ?    ; 0x1C: Mouse position X
    ; mouse_pos_y      dd ?    ; 0x20: Mouse position Y
ends
; =============================================================================
; Request: Version Request
; =============================================================================
struct VMMDEV_GET_HOST_VERSION
    header     VMMDEV_HEADER
    major      dw ?
    minor      dw ?
    build      dd ?
    revision   dd ?
    features   dd ?
ends

; =============================================================================
; Request: ReportGuestInfo (VMMDevReq_ReportGuestInfo = 50)
; =============================================================================
struct VMMDEV_REPORT_GUEST_INFO
    header              VMMDEV_HEADER
    interface_version   dd ?    ; VMMDEV_VERSION (0x00010004)
    os_type             dd ?    ; VBOXOSTYPE_*
ends

; =============================================================================
; Request: ReportGuestInfo2 (VMMDevReq_ReportGuestInfo2 = 58)
; Used in vgdrvReportGuestInfo
; =============================================================================
struct VMMDEV_GUEST_INFO2
    additions_major      dw ?    ; VBOX_VERSION_MAJOR
    additions_minor      dw ?    ; VBOX_VERSION_MINOR
    additions_build      dd ?    ; VBOX_VERSION_BUILD
    additions_revision   dd ?    ; VBOX_SVN_REV
    additions_features   dd ?    ; VBOXGSTINFO2_F_REQUESTOR_INFO
    szName               rb 128  ; VBOX_VERSION_STRING
ends

struct VMMDEV_REPORT_GUEST_INFO2
    header              VMMDEV_HEADER
    guest_info          VMMDEV_GUEST_INFO2
ends

; =============================================================================
; Request: GetHypervisorInfo (VMMDevReq_GetHypervisorInfo = 2)
; =============================================================================
struct VMMDEV_REQ_HYPERVISOR_INFO
    header              VMMDEV_HEADER
    hypervisorStart     dd ?    ; GCPhys32
    hypervisorSize      dd ?
ends

; =============================================================================
; Request: SetHypervisorInfo (VMMDevReq_SetHypervisorInfo = 3)
; =============================================================================
struct VMMDEV_SET_HYPERVISOR_INFO
    header              VMMDEV_HEADER
    hypervisorStart     dd ?    ; GCPhys32
    hypervisorSize      dd ?
ends

; =============================================================================
; Request: AcknowledgeEvents (VMMDevReq_AcknowledgeEvents = 41)
; In code: VMMDevEvents
; =============================================================================
struct VMMDEV_EVENTS
    header              VMMDEV_HEADER
    events              dd ?    ; IN/OUT: event mask
ends

; Alias for compatibility
struct VMMDEV_ACKNOWLEDGE_EVENTS
    header              VMMDEV_HEADER
    events              dd ?
ends

; =============================================================================
; Request: CtlGuestFilterMask (VMMDevReq_CtlGuestFilterMask = 42)
; guestEventFilter = (guestEventFilter | u32OrMask) & ~u32NotMask
; =============================================================================
struct VMMDEV_CTL_GUEST_FILTER_MASK
    header            VMMDEV_HEADER
    or_mask           dd ?    ; OR mask
    not_mask          dd ?    ; NOT mask
ends

; =============================================================================
; Request: SetGuestCapabilities (VMMDevReq_SetGuestCapabilities = 55)
; guestCaps = (guestCaps | u32OrMask) & ~u32NotMask
; VMMDevReqGuestCapabilities2 = VMMDevReq_SetGuestCapabilities
; =============================================================================
struct VMMDEV_SET_GUEST_CAPABILITIES2
    header              VMMDEV_HEADER
    or_mask             dd ?    ; OR mask
    not_mask            dd ?    ; NOT mask
ends

; Alias for compatibility
struct VMMDEV_GUEST_CAPS2
    header              VMMDEV_HEADER
    or_mask             dd ?
    not_mask            dd ?
ends

; =============================================================================
; Request: GetDisplayChangeRequest2 (VMMDevReq_GetDisplayChangeRequest2 = 54)
; =============================================================================
struct VMMDEV_GET_DISPLAY_CHANGE_REQUEST2
    header    VMMDEV_HEADER
    x_res     dd ?
    y_res     dd ?
    bpp       dd ?
    event_ack dd ?   ; BOOL: 0/1 (false/true)
    display   dd ?   ; display index (0 for primary)
ends

; =============================================================================
; Request: ReportGuestStatus (VMMDevReq_ReportGuestStatus = 61)
; =============================================================================
struct VBOXGUEST_STATUS
    facility            dd ?    ; VBoxGuestFacilityType_*
    status              dd ?    ; VBoxGuestFacilityStatus_*
    flags               dd ?
ends

struct VMMDEV_REPORT_GUEST_STATUS
    header              VMMDEV_HEADER
    guestStatus         VBOXGUEST_STATUS
ends

; =============================================================================
; Memory Ballooning Structures
; =============================================================================

; Request: GetMemBalloonChangeRequest
struct VMMDEV_GET_MEM_BALLOON_CHANGE_REQUEST
    header              VMMDEV_HEADER
    eventAck            dd ?
    cBalloonChunks      dd ?
    cPhysMemChunks      dd ?
ends

; Request: ChangeMemBalloon
struct VMMDEV_CHANGE_MEM_BALLOON
    header              VMMDEV_HEADER
    cPages              dd ?
    fInflate            dd ?    ; true = inflate, false = deflate
    aPhysPage           rd VMMDEV_MEMORY_BALLOON_CHUNK_PAGES
ends

; =============================================================================
; Internal Driver Structures
; =============================================================================

struct VBOXGUEST_WAIT
    Event               dd ?        ; RTSEMEVENTMULTI handle
    ListNode_next       dd ?        ; RTListNode::pNext
    ListNode_prev       dd ?        ; RTListNode::pPrev
    fReqEvents          dd ?        ; requested events
    fResEvents          dd ?        ; received events
    pSession            dd ?        ; session
    pHGCMReq            dd ?        ; HGCM request (if any)
    fPendingWakeUp      dd ?        ; deferred wakeup flag
    fFreeMe             dd ?        ; free-me flag
ends

struct VBOXGUEST_SESSION
    Process             dd ?        ; RTPROCESS
    R0Process           dd ?        ; RTR0PROCESS
    pDevExt             dd ?        ; device
    fRequestor          dd ?        ; VMMDEV_REQUESTOR_*
    fUserSession        dd ?        ; bool
    SessionSpinlock     dd ?        ; spinlock for session synchronization
    ListNode_next       dd ?        ; RTListNode::pNext
    ListNode_prev       dd ?        ; RTListNode::pPrev
    fEventFilter        dd ?        ; event filter mask
    fMouseStatus        dd ?        ; mouse status
    fCapabilities       dd ?        ; capabilities
    fAcquiredGuestCaps  dd ?        ; acquired capabilities
    aHGCMClientIds      rd 32       ; HGCM client IDs
    fPendingCancelWaitEvents dd ?   ; bool
    u32MousePosChangedSeq dd ?      ; mouse position change sequence
ends

; =============================================================================
; Memory Ballooning Internal Structures
; =============================================================================

struct VBOXGUEST_MEMBALLOON
    hMtx                dd ?        ; mutex
    cChunks             dd ?        ; current chunk count
    cMaxChunks          dd ?        ; maximum chunk count
    fUseKernelAPI       dd ?        ; whether to use kernel API
    paMemObj            dd ?        ; pointer to memory object array
    pOwner              dd ?        ; owner (session)
ends

; =============================================================================
; Bit Usage Tracker Structure
; =============================================================================
struct VBOXGUEST_BITUSAGE_TRACKER
    acPerBitUsage       rd 32       ; bit usage counters (0..31)
    fMask               dd ?        ; resulting mask
ends
