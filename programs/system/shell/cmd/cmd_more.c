#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <sys/ksys.h>
#include "../globals.h"
#include "../prototypes.h"

int cmd_more(char file[])
{

	ksys70_t k70;
	ksys_bdfe_t bdvk;
	unsigned result, i;
	unsigned long long filesize, pos;
	char buf[81]; // ����
	char *temp = (char *)malloc(FILENAME_MAX);
	unsigned flags;

	if (strlen(file) < 1)
	{
		printf(CMD_MORE_USAGE);
		return true;
	}

	if ('/' == file[0])
	{
		strcpy(temp, file);

		if (!file_check(temp))
		{
			file_not_found(file);
			return false;
		}
	}
	else
	{
		strcpy(temp, cur_dir);
		if (temp[strlen(temp) - 1] != '/')
			strcat(temp, "/"); // add slash
		strcat(temp, file);

		if (!file_check(temp))
		{
			file_not_found(file);
			return false;
		}
	}

	k70.p00 = 5;
	k70.p04 = k70.p12 = 0;
	// k70.p08 = 0;
	k70.p16 = (unsigned)&bdvk;
	k70.p20 = 0;
	k70.p21 = temp;

	result = _ksys70(&k70).status; // ����砥� ���ଠ�� � 䠩��
	if (0 != result)
		return false;

	filesize = bdvk.size; // ����砥� ࠧ��� 䠩��

	buf[80] = 0;
	flags = con_get_flags();

	for (pos = 0; pos < filesize; pos += 80)
	{

		memset(buf, 0, 80);

		k70.p00 = 0;
		k70.p04 = pos;
		//	k70.p08 = 0;   // bug for over 4Gb files, but "more" is unusable there
		k70.p12 = 80;
		k70.p16 = (unsigned)buf;
		k70.p20 = 0;
		k70.p21 = temp;

		result = _ksys70(&k70).status; // �⥭�� 80 ᨬ�����
		for (i = 0; i < 80; i++)
		{

			if (27 == buf[i])
				con_set_flags(flags | 0x100);
			else
				con_set_flags(flags);

			printf("%c", buf[i]);
		}
		if (0 != result)
		{
			con_set_flags(flags);
			printf("\n\r");
			return true;
		}
	}

	con_set_flags(flags);

	printf("\n\r");
	free(temp);

	return true;
}
