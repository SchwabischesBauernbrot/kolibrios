
#include <string.h>
#include <stdlib.h>
#include <sys/ksys.h>

#include "program_console.h"

char *buffer;  // �ᯮ������ ⮫쪮 ���� ����������� �������, ���⮬� ����� ᤥ���� �� ������쭮� ��६�����
char name[32]; // ��� �㦭� ��� ��� ᮧ����� ������, ⠪ � ��� 㤠�����, ���⮬� ����� ᤥ���� �� ������쭮� ��६�����

int sc_init() // ���樠������ - ᮧ����� ����������� ������
{

	ksys_thread_t buf1k;
	unsigned PID;
	int result;

	_ksys_thread_info(&buf1k, -1); // ����砥� ���� (-1) �����䨪��� �����
	PID = buf1k.pid;

	itoa(PID, name); // �ନ�㥬 �� ����� ����� ��ப�
	strcat(name, "-SHELL");

	*buffer = NULL;
	result = _ksys_shm_open(name, KSYS_SHM_OPEN_ALWAYS | KSYS_SHM_WRITE, 1024 * 16, &buffer); // ᮧ��� ������� (16 �����)

	return result;
}

void sc_puts(char *str)
{
	*buffer = SC_PUTS;
	strcpy(buffer + 1, str);
	while (*buffer)
		_ksys_delay(5);
}

void sc_exit()
{
	*buffer = SC_EXIT;
	while (*buffer)
		_ksys_delay(5);
	_ksys_shm_close(name);
}

void sc_gets(char *str)
{
	*buffer = SC_GETS;
	while (*buffer)
		_ksys_delay(5);
	strcpy(str, buffer + 1);
}

char sc_getc()
{
	*buffer = SC_GETC;
	while (*buffer)
		_ksys_delay(5);
	return *(buffer + 1);
}

void sc_putc(char c)
{
	*buffer = SC_PUTC;
	*(buffer + 1) = c;
	while (*buffer)
		_ksys_delay(5);
}

void sc_cls()
{
	*buffer = SC_CLS;
	while (*buffer)
		_ksys_delay(5);
}

void kol_main()
{

	char string[256];

	sc_init();

	sc_cls();
	sc_puts("This is a test console application for Shell\n\r");
	sc_puts("Type a string (255 symbols max): ");
	sc_gets(string);
	sc_puts("You typed:\n\r");
	sc_puts(string);
	sc_puts("Press any key: ");
	string[0] = sc_getc();
	sc_puts("\n\rYou pressed: ");
	sc_putc(string[0]);

	sc_exit();
}
