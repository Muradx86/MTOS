#include "GlobalMemmap.h"
#include "keyboard.h"
#include "vga.h"
#include "util.h"
#include "ExternASM.h"
#include "port.h"
#include "speaker.h"
#include "MAllocFree.h"
#define MAX_CHAR 80

typedef struct Cmd{
	int num;
	char* cmd;
	struct Cmd* next;
}CmdCtrl;
CmdCtrl* CmdHistory;

extern uint32_t MaxAlloc;
extern bool shift_clicked;
char buf[MAX_CHAR];
int j;

void cmd_fetch()
{
	printk("\n M   M TTTTT  OOO   SSSSS \n");
	printk(" MM MM   T   O   O S      \n");
	printk(" M M M   T   O   O  SSSS  \n");
	printk(" M   M   T   O   O     S  \n");
	printk(" M   M   T    OOO  SSSSS  \n\n");
	printk("Uptime: %d seconds\n",*(volatile uint32_t*)TIMER);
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
	MemSetU16((void*)0xB8000,' '|(COLOR<<8),80*25);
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
	char temp[32],c[32]; //le stands for little endian.
	uint32_t xx,i;
	
	for(xx=0;buf[idx];xx++,idx++)
		temp[xx]=buf[idx];
	temp[xx]='\0';
	
	uint32_t addres=Hex2Dec(temp);
	char* ptr=(char*)addres;
	for(i=0;i!=8;i++)
		c[i]=*(ptr+i);
	c[0]=c[7];
	c[1]=c[6];
	c[2]=c[5];
	c[3]=c[4];
	c[4]=c[3];
	c[5]=c[2];
	c[6]=c[1];
	c[7]=c[0];
	c[8]='\0';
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
	if(inb(0x60)==0x3B){
		StrCpy(CmdHistory->cmd,buf);
		j+=1;
		return;
	}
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
	c[j]=0;
	

	if(StrCmp("help",c)==0){
		printk("Available commands:\n help fetch whereami cout\n reboot beep cls peek poke insmem jmp off\n");	
	}
	else if(StrCmp("fetch",c)==0)
		cmd_fetch();
	else if(StrCmp("beep",c)==0)
		Beep(40,80);
	else if(StrCmp("reboot",c)==0)
		cmd_reboot();
	else if(StrCmp("info registers",c)==0)
		cmd_info_registers();
	else if(StrCmp("whereami",c)==0)
		cmd_whereami();
	else if(StrCmp("cls",c)==0)
		cmd_cls();
	else if(StrnCmp("cout",c,3)==0)
		cmd_echo(buf,5);	
	else if(StrnCmp("peek",c,3)==0)
		cmd_peek(buf,5);
	else if(StrnCmp("poke",c,3)==0)
		cmd_poke(buf,5);
	else if(StrnCmp("jmp",c,2)==0)
		cmd_jmp(buf,4);
	else if(StrCmp("off",c)==0)
		outw(0x604,0x2000);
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
	else
		printk("Unknown cmd:%s\n",buf);
}

void term_start()
{
//History for shell.
	CmdHistory=FFMalloc(200);  //1
	CmdCtrl* traversal=CmdHistory;

	CmdHistory->cmd=NULL;
	CmdHistory->next=FFMalloc(200);  //2
	CmdHistory->next->cmd=NULL;
	
	CmdHistory->next->next=FFMalloc(200);  //3 cmds.
	CmdHistory->next->next->cmd=NULL;
	CmdHistory->next->next->next=NULL;
		
	if(CmdHistory->next->next==NULL)
		printk("ERROR\n");

	while(TRUE){
		__asm__ volatile(
			"PAUSE"
		);
		print("~# ");
		readline();
		if(j>0){
			parse_cmd(buf);
	
			while(traversal!=NULL){
				traversal=traversal->next;
				if(traversal->cmd==NULL) //The first empty one gets cmd.
					traversal->cmd=buf;
			}			
		}
	}
}
