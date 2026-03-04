; =============================================================================
; Модуль      : Heartbeat Service Constants
; Файл        : data/heartbeat/constants.inc
; Назначение  : VMMDev heartbeat мониторинг гостя (запросы и события)
; =============================================================================

VMMDEV_REQ_GUEST_HEARTBEAT      equ 217  ; VMMDevReq_GuestHeartbeat, Отправка heartbeat
VMMDEV_REQ_HEARTBEAT_CONFIGURE  equ 218  ; VMMDevReq_HeartbeatConfigure, Настройка heartbeat

VBOXGUEST_EVENTS_OR_MASK     equ ( VBOXGUEST_EVENTS_OR_MASK or VMMDEV_EVENT_GUEST_HEARTBEAT or VMMDEV_EVENT_GUEST_HEARTBEAT_TIMEOUT)
VBOXGUEST_GUEST_CAPS_OR_MASK equ ( VBOXGUEST_GUEST_CAPS_OR_MASK or VMMDEV_GUEST_SUPPORTS_GUEST_HEARTBEAT )
