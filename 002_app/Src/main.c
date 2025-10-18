#include <stdio.h>
#include "bsp.h"

int main()
{
	bsp_init();
	printf("\r\n");
	printf("==========================\r\n");
	printf("\r\nApplication ready: ");
	printf("Firmware version: 1.3\r\n");
	printf("==========================\r\n");

	while(1)
	{

	}

	return 0;
}
