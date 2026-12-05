#include <stdint.h>
#include "ExternASM.h"
#include "vga.h"

void UAsm(uint8_t* eip)
{//Unassemble 20 inst
	uint8_t bytes[21];
	int i;
	for(i=0;i<20;i++)
		bytes[i]=eip[i];
	for(i=0;i<20;i++)
		printk("%u,",bytes[i]);
}
