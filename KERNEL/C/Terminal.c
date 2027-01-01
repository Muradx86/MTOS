#include "GlobalMemmap.h"
#include "keyboard.h"
#include "vga.h"
#include "util.h"
#include "ExternASM.h"
#include "port.h"
#include "speaker.h"
#include "MAllocFree.h"
#include "ata.h"
#define MAX_CHAR 80

typedef struct Cmd{
	int num;
	char* cmd;
	struct Cmd* next;
}CmdCtrl;
CmdCtrl* CmdHistory;

extern void medit_init();
extern uint32_t MaxAlloc;
extern bool shift_clicked;
extern void arbitrary();
extern void Uoi(void* ip);

char buf[MAX_CHAR];
int j;

void load_bootkit()
{
	MemSet((void*)0x8000,0,512);
	void (*fptr)()=arbitrary;
	char* ptr=(char*)fptr;
	ptr[510]=0x55;
	ptr[511]=0xAA;
	ptr=MemCpy((void*)ptr,(void*)0x8000,512);
	int i;
	for(i=0;i<512;i++){
		if(ptr[i]==0x66)
			ptr[i]=0x90;  //Eliminate all 32 bit insts.
	}
	ata_write(0,(uint8_t*)ptr,1);	
}

void cmd_info_registers()
{
	uint32_t rbuf[8];
	rbuf[4]=GetIp();
	__asm__ volatile(
		"NOP"
		:"=a"(rbuf[0]),"=b"(rbuf[1]),"=c"(rbuf[2]),"=d"(rbuf[3])
	);
	int xx;
	for(xx=0;xx<5;xx++)
		printk("0x%u\n",rbuf[xx]);
}

void cmd_reboot()
{
	void* ptr_destroy;
	__asm__ volatile(
		".intel_syntax noprefix\n"
		"SIDT [EBP-64]\n"
		"MOV DWORD PTR [EBP-64],0xDEAD\n"
		"LIDT [EBP-64]\n"
		".att_syntax prefix"
		:"=a"(ptr_destroy)
	);
	MemSetU32(ptr_destroy,0xDEAD,80);
	__asm__ volatile("INT $0");
}

void cmd_whereami()
{
	uint32_t stack_frame;
	__asm__ volatile(
		".intel_syntax noprefix\n"
		"LEA EAX,[ESP]\n"
		".att_syntax prefix"
		:"=a"(stack_frame)
	);
	printk("Stack - 0x%u\n",stack_frame);
	printk("Program counter - 0x%u\n",GetIp());
}

void cmd_cls()
{
	struct Cursor CCursor;
	MemSetU16((void*)0xB8000,' '|(0x0f<<8),80*25);
	CCursor.column=0;
	CCursor.line=0;
	update_cursor(CCursor.column,CCursor.line);
}

void cmd_echo(char* buf,int idx)
{
	char temp[60];
	uint32_t xx;
	for(xx=0;buf[idx];idx++,xx++)
		temp[xx]=buf[idx];
	temp[xx]='\0';
	printk("%s\n",temp);
}

void cmd_peek(char* buf,int idx)
{
	if(StrLen(buf)==0){
		printc("$RED$Usage: peek [addres]\n");
		return;
	}
	char temp[32]; //le stands for little endian.
	uint32_t xx;
	
	for(xx=0;buf[idx];xx++,idx++)
		temp[xx]=buf[idx];
	temp[xx]='\0';
	
	uint32_t addres=Hex2Dec(temp);
	printk("%u\n",*(volatile uint32_t*)addres);
}

void cmd_poke(char* buf,int idx)
{
	if(StrLen(buf)==0){
		printc("$RED$Usage: poke [addres] [value16]\n");
		return;
	}
	char memory[32],value[32];
	uint32_t xx,v,m;

	for(xx=0;buf[idx]!=' ';idx++,xx++)
		memory[xx]=buf[idx];
	memory[xx]='\0';
	idx+=1;
	for(xx=0;buf[idx];idx++,xx++)
		value[xx]=buf[idx];
	value[xx]='\0';
	
	v=Hex2Dec(value);
	m=Hex2Dec(memory);
	*(volatile uint32_t*)m=v; //Finish em!
}

void cmd_jmp(char* buf,int idx)
{//Doesn't automatically RET!
	char memory_area[32];
	uint32_t xx,mem32;
	for(xx=0;buf[idx];idx++,xx++)
		memory_area[xx]=buf[idx];
	memory_area[xx]='\0';
	mem32=Hex2Dec(memory_area);
	((void(*)(void))mem32)();	
}

void readline()
{
	char c;
	j=0;
	MemSetU16((void*)buf,0,5);
	shift_clicked=false;
	while(TRUE){
		__asm__ volatile(
			"PAUSE"
		);
		c=getchar();
		switch(c){
			case '\n':
				vga_putchar('\n');
				return;
			case '\b':
				if(j==0)
					break;
				vga_putchar('\b');
				buf[j]=0;
				j--;
				break;
			case '\t':
				vga_putchar('\t');
				break;
					
			default:
				if(j<MAX_CHAR-1&&c){
					vga_putchar(c);
					buf[j++]=c;
				}
				break;
		}
	}
}

void parse_cmd(char* c)
{
	c[j]='\0';
	

	if(StrCmp("help",c)==0){
		printk("Available commands:\nhelp fetch\n reboot cls peek poke insmem jmp off\n");	
	}
	else if(StrCmp("beep",c)==0)
		Beep(40,80);
	else if(StrCmp("reboot",c)==0)
		cmd_reboot();
	else if(StrCmp("cls",c)==0)
		cmd_cls();
	else if(StrnCmp("peek",c,3)==0)
		cmd_peek(buf,5);
	else if(StrnCmp("poke",c,3)==0)
		cmd_poke(buf,5);
	else if(StrnCmp("jmp",c,2)==0)
		cmd_jmp(buf,4);
	else if(StrCmp("off",c)==0)
		outw(0x604,0x2000);
	else if(StrCmp("load",c)==0)
		load_bootkit();
	else if(StrCmp("insmem",c)==0){
		uint16_t insmem_status=*(volatile uint32_t*)FLAG_IO_BOOT;
		if(insmem_status==0xFFFF){
			printc("$RED$Could not detect memory");
			vga_putchar('\n');
			return;
		}else{
			printc("$GREEN$Installed memory(MB) -");
		    printk("%d\n",*(volatile uint32_t*)TMP_IO);
		}	
	}
	else if(StrCmp("ed",buf)==0)
		medit_init();
	else
		printk("Unknown cmd:%s\n",buf);
}

void term_start()
{		
	while(TRUE){
		__asm__ volatile("PAUSE");
		print("~> ");
		readline();
		if(j>0){
			parse_cmd(buf);
		}
	}
}
