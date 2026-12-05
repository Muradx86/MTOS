#ifndef VGA_H
#define VGA_H

#define COLOR 0x9F //Default Color.

#include <stdint.h>
void print(char* c);
//void coordinate_print(const char* s,uint32_t x,uint32_t y);
void coordinate_multi_print(const char* s,char c,uint32_t x,uint32_t y,uint8_t color);
void drawSmiley(void);
void printk(char* fmt,...);

void vga_putchar(char c);
void update_cursor(uint16_t x,uint16_t y);
void init_cursor(uint8_t x,uint8_t y);
void putch(char c);
void printc(char* s); //PrintColor("$RED$hi $GREEN$how are you");

#define ADDRES(x,y) ((0xB8000+(y*80+x)))

struct Cursor{
	int32_t column,line;
};
#endif
