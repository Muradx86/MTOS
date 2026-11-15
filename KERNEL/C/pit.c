#include <stdint.h>
#include <stddef.h>
#include "pit.h"
#include "port.h"
#include "vga.h"
#include "MAllocFree.h"
#include "GlobalMemmap.h"
struct TimeData* Data;
static int cnt_down,cnt_secs=0;
volatile uint32_t* mmio_second=(volatile uint32_t*)TIMER;
void Set0()
{		
	*mmio_second=0;
}
void Sleep(int millis)
{
	cnt_down=millis;
	while(cnt_down)
		__asm__ volatile("NOP");
}
void IRQ32Handler()
{
	cnt_secs++;
	if(cnt_secs==100){
		*mmio_second+=1;
		cnt_secs=0;
	}
	if(cnt_down>0)
		cnt_down--;
}
void SetFrequency(uint32_t freq)
{
	uint32_t get_freq = FREQUENCY / freq;
	outb(0x43,0x36);
	outb(0x40,(uint8_t)(get_freq));
	outb(0x40,(uint8_t)(get_freq >> 8));
}
