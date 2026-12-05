#include "vga.h"
#include "ExternASM.h"
#include "GlobalMemmap.h"
#include "keyboard.h"
#include "MAllocFree.h"
#include "port.h"

typedef struct{
	int x,y;
}cptr;
cptr* cursor;

void user();
void medit_compile();

void medit_init()
{
	void* buf=FFMalloc(80*50*2);  //Save old screen.
	if(buf==NULL){
		coordinate_multi_print("Alloc NULL\n",0,10,10,0x40);
		return;
	}
	MemCpy((void*)VGA_BUF,buf,80*50);	
	volatile uint16_t* vbuf=(volatile uint16_t*)VGA_BUF;
	MemSetU16((void*)VGA_BUF,0x4f20,80*25);
	update_cursor(0,1);
	
	int i;
	for(i=0;i<80;i++)
		vbuf[i]=0xB2|(0x4f<<8);
	coordinate_multi_print(" Medit code editor ",0,23,0,0x40);

	cursor=(cptr*)FFMalloc(20);
	cursor->x=0;
	cursor->y=1;
	user();
	
	MemCpy(buf,(void*)VGA_BUF,80*50); //Restore old screen.
	update_cursor(0,4);
	FFFree(buf);	
	FFFree(cursor);	
}

void user()
{
	char ch;
	while(1){
		if(inb(0x60)==0x1)	return;
		if(inb(0x60)==0x3B) medit_compile();
		ch=getchar();
		if(ch){
			coordinate_multi_print(NULL,ch,cursor->x++,cursor->y,0x4f);
			update_cursor(cursor->x,cursor->y);
		}
	}
}

void medit_compile()
{
	__asm__("NOP");
}
