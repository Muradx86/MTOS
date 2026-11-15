#include "idt.h"
#include <stdint.h>
#include <stdbool.h>
#include "vga.h"
#include "pit.h"
#include "port.h"
#include "speaker.h"
#include "util.h"
#include "keyboard.h"
#include "graphics.h"
#include "ExternASM.h"
#include "MAllocFree.h"
extern void id_mapping(void);
extern void colorize(void);
extern void testif(void);
extern void enable_paging(void);
extern void keyboard_init();
extern void term_start();
extern void mouse_init(void);
extern void alloc_test();
extern void fun_test();
extern void StartAnimate();
extern void UAsm(uint32_t* eip);
void kernel()
{//The kernel is a fun zone also.
	__asm__ volatile(
	".intel_syntax noprefix\n"
	 "MOV EAX,CR0\n"
	 "BTC EAX,5\n"
	 "MOV CR0,EAX\n"
	 "FNINIT\n"
	 ".att_syntax prefix"
	);
	load_idt();
	SetFrequency(100);
	Set0();

	colorize();
	keyboard_init();
//	id_mapping();
	*(volatile uint64_t*)0xffffffffffffffff = 'f';
	print("------------------------------MTOS initialized!-----------------------------------\n");
	//mouse_init();
	print("----------------------------Welcome MTOS 32-bit OS------------------------------\n");
	init_cursor(4,30);
	FFHeapInit();
	printc("$RED$Type help for commands");print("\n");
	term_start();
		//fun_test();
	while(TRUE) asm volatile("HLT");
}
