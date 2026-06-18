#ifndef GLOBALS_RUS_H
#define GLOBALS_RUS_H

#include "../locale.h"

/* WARNING: SAVE ONLY IN CP866 ENCODING! */

const char *COMMAND_RU_HELP[] = {
    "Выводит информацию о программе Shell" ENDL,
    "Показывает и позволяет изменить список синонимов команд" ENDL,
    "Изменяет текущую директорию. Использование:" ENDL "cd <директория>" ENDL,
    "Очищает экран" ENDL,
    "Копирует файл" ENDL,
    "Перемещает файл" ENDL,
    "Переименовывает файл" ENDL,
    "Показывает текущую дату и время" ENDL,
    "Выводит данные на экран. Использование:" ENDL "echo <данные>" ENDL,
    "Завершение работы Shell" ENDL,
    "Показывает объём оперативной памяти: всей, свободной и используемой" ENDL,
    "Справка по командам. Использование:" ENDL "help ;список всех команд" ENDL "help <команда> ;справка по команде" ENDL,
    "Список использованных команд" ENDL,
    "Печатает лого и информацию о системе." ENDL,
    "Убивает процесс. Использование:" ENDL "kill <PID процесса>" ENDL "kill all" ENDL,
    "Убивает все процессы по имени. Использование:" ENDL "pkill <имя_процесса>" ENDL,
    "Выводит список файлов. Использование:" ENDL "ls ;список файлов в текущем каталоге" ENDL "ls <директория> ;список файлов из заданной директории" ENDL,
    "list working driver " ENDL,
    "Создает каталог и родительские каталоги при необходимости. Использование:" ENDL "mkdir <имя/папки>" ENDL,
    "Выводит содержимое файла на экран. Использование:" ENDL "more <имя файла>" ENDL,
    "Выводит список процессов" ENDL "  Если указано <имяпроцесса>, показывает больше данных и сохраняет LASTPID" ENDL,
    "Показывает имя текущей директории" ENDL,
    "Перезагружает компьютер или ядро KolibriOS. Использование:" ENDL "reboot ;перезагрузить ПК" ENDL "reboot kernel ;перезапустить ядро Kolibri" ENDL,
    "Удаляет файл. Использование:" ENDL "rm <имя файла>" ENDL,
    "Удаляет папку. Использование:" ENDL "rmdir <директория>" ENDL,
    "Выключает компьютер" ENDL,
    "Останавливает работу Shell'а на заданное время. Использование:" ENDL "sleep <интервал в сотых доля секунды>" ENDL "  Пример:" ENDL "sleep 500 ;пауза на 5 сек." ENDL,
    "Создаёт пустой файл или изменяет дату/время создания файла. Использование:" ENDL "touch <имя файла>" ENDL,
    "Показывает uptime" ENDL,
    "Показывает версию. Использование:" ENDL "ver ;версия Shell" ENDL "ver kernel ;версия и номер ревизии ядра KolibriOS" ENDL "ver cpu ;информация о процессоре" ENDL,
    "Приостанавливает выполнение команд. Использование:" ENDL "waitfor ;ожидаем предыдущий запущенный процесс LASTPID" ENDL "waitfor <PID>;ждем завершения процесса с указанным PID" ENDL,
};

inline void set_rus()
{
    HELPS = COMMAND_RU_HELP;

    CMD_ABOUT_MSG = "Shell %s" ENDL;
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
}

#endif // GLOBALS_RUS_H
