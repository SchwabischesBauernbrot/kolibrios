; =============================================================================
; Модуль      : Guest Properties Constants
; Файл        : data/guest_props/constants.inc
; Назначение  : HGCM сервис "VBoxGuestPropSvc" функции и константы
; =============================================================================

; HGCM function numbers (guest side)
GUEST_PROP_FN_GET_PROP          equ 1   ; Получить свойство
GUEST_PROP_FN_SET_PROP          equ 2   ; Установить свойство (с флагами)
GUEST_PROP_FN_DEL_PROP          equ 4 ; ?? 3   ; Удалить свойство
GUEST_PROP_FN_SET_PROP_VALUE    equ 3 ; ?? 4   ; Установить значение (без флагов)
GUEST_PROP_FN_ENUM_PROPS        equ 5   ; Перечислить свойства
GUEST_PROP_FN_GET_NOTIFICATION  equ 6   ; Ожидать уведомления об изменении

; GUEST_PROP_FN_HOST_SET_PROP_VALUE equ 4 ; недоступно гостю

; Максимальные размеры
GUEST_PROP_MAX_NAME_LEN         equ 256
GUEST_PROP_MAX_VALUE_LEN        equ 1024
GUEST_PROP_MAX_FLAGS_LEN        equ 128
GUEST_PROP_ENUM_BUF_SIZE        equ 4096

; Количество HGCM параметров для разных операций
GUEST_PROP_GET_PARM_COUNT       equ 4   ; name, value, timestamp, flags
GUEST_PROP_SET_PARM_COUNT       equ 3   ; name, value, flags
GUEST_PROP_SET_VALUE_PARM_COUNT equ 2   ; name, value
GUEST_PROP_DEL_PARM_COUNT       equ 1   ; name
GUEST_PROP_ENUM_PARM_COUNT      equ 3   ; patterns, buffer, size

; Стандартные свойства для установки при инициализации
; /VirtualBox/GuestInfo/OS/Product      = "KolibriOS"
; /VirtualBox/GuestInfo/OS/Release      = "1.0"
; /VirtualBox/GuestAdd/VersionExt       = "1.0.0"
; /VirtualBox/GuestAdd/Revision         = "1"

; Маска событий: Guest Properties не используют VMMDev события напрямую
GUEST_PROP_EVENT_MASK           equ 0
; Capabilities: не требует отдельных guest caps
GUEST_PROP_CAPS_MASK            equ 0
