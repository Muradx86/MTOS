#include "vga.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include "util.h"
#include "port.h"
#include "ExternASM.h"

#define RED      0x4F
#define BLACK    0x0F
#define GREEN    0x2F
#define MAGENTA  0x5F
#define YELLOW   0x6F
#define BLUE     0x1F

#define BUF_SIZE 10
#define WIDTH    80
#define HEIGHT   25

extern void colorize();

struct Cursor* Cursor;

void Scroll()
{
	void* ptr=(void*)0xb8000;
	int i;
	for(i=0;i<25;i++){
		MemCpyU16(ptr+160,ptr,80);
		ptr+=160;
	}
}

void newline()
{
	Cursor->line+=1;
	Cursor->column = 0;
	update_cursor(Cursor->column,Cursor->line);
	if(Cursor->line==25){
		Scroll();
		update_cursor(0,24);
	}
}
void init_cursor(uint8_t x,uint8_t y)
{
	outb(0x3D4,0xA);
	outb(0x3D5,x);
	outb(0x3D4,0xB);
	outb(0x3D5,y);
//	Cursor->line=y;
//	Cursor->column=x;
}
void update_cursor(uint16_t x,uint16_t y)
{
	uint16_t addres = y*WIDTH + x;
	outb(0x3D4,0xF);
	outb(0x3D5,(uint8_t)(addres & 0xFF));
	outb(0x3D4,0xE);
	outb(0x3D5,(uint8_t)(addres >> 8));
	Cursor->line=y;
	Cursor->column=x;
}
void putch(char c)
{
	static volatile uint16_t* vga_mem = (volatile uint16_t*)0xb8000;
	if(c=='\n')
		newline();
	vga_mem[WIDTH * Cursor->line + Cursor->column++] = c | (COLOR << 8);
}
void vga_putchar(char c)
{//Mostly used for keyboard.
	static volatile uint16_t* videomem = (volatile uint16_t*)0xb8000;
	switch (c){
		case '\n':
			newline();
			break;
		case '\b':
			Cursor->column--;
			videomem[WIDTH * (Cursor->line) + (Cursor->column)] = ' ' | (COLOR << 8);
			if(Cursor->column == 0){
				 (Cursor->line)--;
				 Cursor->column = 80;
			}
			if(Cursor->line < 0)
				Cursor->line = -Cursor->line;
			update_cursor(Cursor->column,Cursor->line);
			break;
		case '\t':
			Cursor->column += 4;
			break;
		default:
			putch(c);
			if(Cursor->column == WIDTH){
				 (Cursor->line)++;
				 Cursor->column = 0;
			}
			break;
	}
	update_cursor(Cursor->column,Cursor->line);
}

void print(char* c)
{	
	while(*c){
		switch (*c){
			case '\n':
				newline();
				break;
			default:
				putch(*c);
				break;
		}
		c++;
	}
	update_cursor(Cursor->column,Cursor->line);
}


void coordinate_multi_print(const char* s,char c,uint32_t x,uint32_t y,uint8_t color)
{
	volatile uint16_t* videomem = (volatile uint16_t*)0xb8000;
	if(c==0&&s!=NULL){
		while(*s)
			videomem[WIDTH * y + x++] = *s++ | (color << 8);
	}else if(s==NULL){
		videomem[WIDTH*y+x]=c | (color<<8);
	}
}
void printk(char* fmt,...)
{
	uint32_t val32,intgr,ptr_int;
	char* p,*string,**ptr_temp;
	va_list argp;
	va_start(argp,fmt);
	for(p = fmt;*p;p++){
		if(*p=='\n'){
			vga_putchar('\n');
			continue;
		}
		if(*p!='%'){
			putch(*p);
			continue;
		}
		switch (*++p){
			case 'U':
			case 'u':
				val32 = va_arg(argp,uint32_t);
				print(utoa(val32,16));
				break;
			case 'S':
			case 's':
				string = va_arg(argp,char*);
				print(string);
				break;
			case 'D':
			case 'd':
				intgr = va_arg(argp,uint32_t);
				print(utoa(intgr,10));
				break;
			case 'p':
			case 'P':
				ptr_temp=(char**)va_arg(argp,char*);
				ptr_int=offset(ptr_temp);
				print(utoa(ptr_int,16));				
				break;
			default:
				if(*p=='\0')
					putch('0');
				else
					putch(*p);
				break;
		}
	}
	va_end(argp);
}
void drawSmiley()
{
	volatile unsigned char* videomem = (volatile unsigned char*)0xb8140;
	volatile uint8_t eyes_times = 0;
	for(volatile uint32_t index = 0;index < 2000;index++){
		if(!(index % 0x140)){
			videomem[index] = '0';
			videomem[index + 1] = 0x0;
			eyes_times++;
			if(eyes_times == 2){
				goto mouth;
			}
		}	
	}
	mouth:
		//piece 1
		*(volatile uint8_t*)0xb814a = '0';
		*(volatile uint8_t*)0xb814b = 0x0;

		//piece 2
		*(volatile uint8_t*)0xb81e8 = '0';
		*(volatile uint8_t*)0xb81e9 = 0x0;

		//piece 3
		*(volatile uint8_t*)0xb828a = '0';
		*(volatile uint8_t*)0xb828b = 0x0;
}

void printc(char* s) //printc("$RED$Hello");
{//Saw from Terry- DolDoc. Tribute.
	volatile uint16_t* videomem=(volatile uint16_t*)0xB8000;
	char* ptr=s,color_buf[BUF_SIZE];
	int saw=0,i=0,hit=0;
	for(;*ptr;ptr++){ //Loop for finding color pattern. 
		saw++;
		if(*ptr=='$'){
			hit++;
			++ptr;
			while(*ptr!='$'){
				color_buf[i++]=*ptr;
				ptr++;
			}
			break;
		}
	}
	color_buf[i]='\0';
	if(!(StrCmp("RED",color_buf))){
		while(*(ptr++ + saw)){
			videomem[WIDTH*Cursor->line+Cursor->column++]=*ptr|(RED<<8);
			update_cursor(Cursor->column,Cursor->line);
		}
	}else if(!(StrCmp("GREEN",color_buf))){
		while(*(ptr++ + saw)){
			videomem[WIDTH*Cursor->line+Cursor->column++]=*ptr|(GREEN<<8);
			update_cursor(Cursor->column,Cursor->line);
		}
	}else if(!(StrCmp("BLACK",color_buf))){
		while(*(ptr++ + saw)){
			videomem[WIDTH*Cursor->line+Cursor->column++]=*ptr|(BLACK<<8);
			update_cursor(Cursor->column,Cursor->line);
		}
	}else if(!(StrCmp("MAGENTA",color_buf))){
		while(*(ptr++ + saw)){
			videomem[WIDTH*Cursor->line+Cursor->column++]=*ptr|(MAGENTA<<8);
			update_cursor(Cursor->column,Cursor->line);
		}
	}else if(!(StrCmp("BLUE",color_buf))){
		while(*(ptr++ + saw)){
			videomem[WIDTH*Cursor->line+Cursor->column++]=*ptr|(BLUE<<8);
			update_cursor(Cursor->column,Cursor->line);
		}
	}else if(!(StrCmp("RNDM",color_buf))){ //Rainbow print.
		while(*(ptr++ + saw)){
			uint8_t RNDM=randomU32()%0xFF; //See Lib.asm
			videomem[WIDTH*Cursor->line+Cursor->column++]=*ptr|(RNDM<<8);
			update_cursor(Cursor->column,Cursor->line);
		}
	}
}
