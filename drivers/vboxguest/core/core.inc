; =============================================================================
; Модуль      : Core Aggregator
; Назначение  : Подключение всех модулей ядра драйвера
; Файл        : core/core.inc
; =============================================================================

include 'core/state.inc'
include 'core/pci.inc'
include 'core/mmio.inc'
include 'core/ports.inc'
include 'core/irq.inc'
include 'core/timer.inc'
include 'core/dispatcher/dispatcher.inc'