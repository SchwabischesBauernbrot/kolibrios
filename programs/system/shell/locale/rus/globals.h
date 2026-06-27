#ifndef GLOBALS_RUS_H
#define GLOBALS_RUS_H

#include "../locale.h"
#include "../../config.h"

/* WARNING: SAVE ONLY IN CP866 ENCODING! */

const cmd_help_t COMMAND_RU_HELP[] = {
    {.cmd = "about", .str = "Выводит информацию о программе Shell" ENDL},
    {.cmd = "alias", .str = "Показывает и позволяет изменить список синонимов команд" ENDL},
    {.cmd = "cd", .str = "Изменяет текущую директорию. Использование:" ENDL "cd <директория>" ENDL},
    {.cmd = "clear", .str = "Очищает экран" ENDL},
    {.cmd = "cp", .str = "Копирует файл" ENDL},
    {.cmd = "mv", .str = "Перемещает файл" ENDL},
    {.cmd = "ren", .str = "Переименовывает файл" ENDL},
    {.cmd = "date", .str = "Показывает текущую дату и время" ENDL},
    {.cmd = "echo", .str = "Выводит данные на экран. Использование:" ENDL "echo <данные>" ENDL},
    {.cmd = "exit", .str = "Завершение работы Shell" ENDL},
    {.cmd = "free", .str = "Показывает объём оперативной памяти: всей, свободной и используемой" ENDL},
    {.cmd = "help", .str = "Справка по командам. Использование:" ENDL "help ;список всех команд" ENDL "help <команда> ;справка по команде" ENDL},
    {.cmd = "history", .str = "Список использованных команд" ENDL},
    {.cmd = "kfetch", .str = "Печатает лого и информацию о системе." ENDL},
    {.cmd = "kill", .str = "Убивает процесс. Использование:" ENDL "kill <PID процесса>" ENDL "kill all" ENDL},
    {.cmd = "pkill", .str = "Убивает все процессы по имени. Использование:" ENDL "pkill <имя_процесса>" ENDL},
    {.cmd = "ls", .str = "Выводит список файлов. Использование:" ENDL "ls ;список файлов в текущем каталоге" ENDL "ls <директория> ;список файлов из заданной директории" ENDL},
    {.cmd = "lsmod", .str = "list working driver " ENDL},
    {.cmd = "mkdir", .str = "Создает каталог и родительские каталоги при необходимости. Использование:" ENDL "mkdir <имя/папки>" ENDL},
    {.cmd = "more", .str = "Выводит содержимое файла на экран. Использование:" ENDL "more <имя файла>" ENDL},
    {.cmd = "ps", .str = "Выводит список процессов" ENDL "  Если указано <имяпроцесса>, показывает больше данных и сохраняет LASTPID" ENDL},
    {.cmd = "pwd", .str = "Показывает имя текущей директории" ENDL},
    {.cmd = "reboot", .str = "Перезагружает компьютер или ядро KolibriOS. Использование:" ENDL "reboot ;перезагрузить ПК" ENDL "reboot kernel ;перезапустить ядро Kolibri" ENDL},
    {.cmd = "rm", .str = "Удаляет файл. Использование:" ENDL "rm <имя файла>" ENDL},
    {.cmd = "rmdir", .str = "Удаляет папку. Использование:" ENDL "rmdir <директория>" ENDL},
    {.cmd = "shutdown", .str = "Выключает компьютер" ENDL},
    {.cmd = "sleep", .str = "Останавливает работу Shell'а на заданное время. Использование:" ENDL "sleep <интервал в сотых доля секунды>" ENDL "  Пример:" ENDL "sleep 500 ;пауза на 5 сек." ENDL},
    {.cmd = "touch", .str = "Создаёт пустой файл или изменяет дату/время создания файла. Использование:" ENDL "touch <имя файла>" ENDL},
    {.cmd = "uptime", .str = "Показывает uptime" ENDL},
    {.cmd = "ver", .str = "Показывает версию. Использование:" ENDL "ver ;версия Shell" ENDL "ver kernel ;версия и номер ревизии ядра KolibriOS" ENDL "ver cpu ;информация о процессоре" ENDL},
    {.cmd = "waitfor", .str = "Приостанавливает выполнение команд. Использование:" ENDL "waitfor ;ожидаем предыдущий запущенный процесс LASTPID" ENDL "waitfor <PID>;ждем завершения процесса с указанным PID" ENDL},
};

inline void set_rus()
{
    HELPS = COMMAND_RU_HELP;

    CMD_HELP = "Shell версия " SHELL_VERSION "\n"
               "Показанные ниже команды определены внутри командного процессора. Чтобы вывести полный список, введите \'help\'.\n"
               "Чтобы вывести справку по функции ?name?, введите \'help name\'.\n";

    CMD_CD_USAGE = "cd <директория>" ENDL;
    CMD_CP_USAGE = "cp <источник> <результат>" ENDL;
    CMD_DATE_DATE_FMT = "Дата [дд.мм.гг]: %x%x.%x%x.%x%x" ENDL;
    CMD_DATE_TIME_FMT = "Время [чч:мм:сс]: %x%x:%x%x:%x%x" ENDL;
    CMD_FREE_FMT = "Всего        [КБ / МБ / %%]:  %-7d / %-5d / 100\n  Свободно     [КБ / МБ / %%]:  %-7d / %-5d / %d\n  Используется [КБ / МБ / %%]:  %-7d / %-5d / %d" ENDL;
    CMD_HELP_AVAIL = "Количество доступных команд: %d" ENDL;
    CMD_HELP_CMD_NOT_FOUND = "Команда '%s' не найдена." ENDL;

    CMD_KILL_USAGE = "kill <PID>" ENDL;
    CMD_MKDIR_USAGE = "mkdir <директория>" ENDL;
    CMD_MORE_USAGE = "more <имя файла>" ENDL;
    CMD_MV_USAGE = "mv <источник> <результат>" ENDL;
    CMD_PKILL_HELP = "pkill <имя процесса>" ENDL;
    CMD_PKILL_KILL = "PID: %u - убит" ENDL;
    CMD_PKILL_NOT_KILL = "PID: %u - не убит" ENDL;
    CMD_PKILL_NOT_FOUND = "Процессов с таким именем не найдено!" ENDL;

    CMD_REN_USAGE = "ren <файл> <новое имя>" ENDL;
    CMD_RM_USAGE = "rm <имя файла>" ENDL;
    CMD_RMDIR_USAGE = "rmdir <директория>" ENDL;
    CMD_SLEEP_USAGE = "sleep <интервал в сотых доляx секунды>" ENDL;
    CMD_TOUCH_USAGE = "touch <имя файла>" ENDL;
    CMD_UPTIME_FMT = "Uptime: %d дней, %d:%d:%d.%d" ENDL;
    CMD_VER_FMT1 = "KolibriOS v%u.%u.%u.%u%s%s%s, ABI ядра: %u.%u" ENDL;
    CMD_WAITFOR_FMT = "Ожидаем завершения PID %d" ENDL;
    EXEC_STARTED_FMT = "'%s' запущен. PID = %d" ENDL;
    EXEC_SCRIPT_ERROR_FMT = "Ошибка в '%s' : скрипт должен начинаться со строчки #SHS" ENDL;
    UNKNOWN_CMD_ERROR = "Ошибка!" ENDL;
    CON_APP_ERROR = "Ошибка в консольном приложении." ENDL;
    FILE_NOT_FOUND_ERROR = "Файл '%s' не найден." ENDL;
    ARG_C_REQUIRE_VALUE = "Аргумент -c требует значение";
}

#endif // GLOBALS_RUS_H
