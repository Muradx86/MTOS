#include "port.h"
#include "ata.h"
#include "ExternASM.h"
#include "vga.h"

#define ATA_DATA 0x1F0
#define ATA_ERROR 0x1F1
#define ATA_FEATURES 0x1F1
#define ATA_SECTOR 0x1F2
#define ATA_LBA_LOW 0x1F3
#define ATA_LBA_MID 0x1F4
#define ATA_LBA_HIGH 0x1F5
#define ATA_DEVICE 0x1F6
#define ATA_STATUS 0x3F6
#define ATA_CMD 0x1F7
#define ATA_DEVICE_CTRL 0x3F6
//ATA Registers

#define BSY (1<<7)
#define DRDY (1<<6)
//ATA Status Flags


void ata_write(int lba,uint16_t* buf,int sectorcnt)
{
	asm volatile("CLI");
	while(!(inb(ATA_STATUS)&DRDY) && (inb(ATA_STATUS)&BSY) ) ;
	
	outb(ATA_DEVICE,0xE0|((lba>>24)&0x0F)); //highest 4 bit and LBA select.
	outb(ATA_SECTOR,sectorcnt);
	outb(ATA_LBA_LOW,(uint8_t)lba);
	outb(ATA_LBA_MID,(uint8_t)((lba)>>8));
	outb(ATA_LBA_HIGH,(uint8_t)((lba)>>16));
	outb(ATA_CMD,0x30);

	while(inb(ATA_STATUS)&BSY);
	int i;
	for(i=0;i<256;i++){
		outw(ATA_DATA,buf[i]);
	}

	if(inb(ATA_ERROR)&0x80)
		printk("[ERROR] Bad Block\n");
		
	while(inb(ATA_STATUS)&0x80);
	outb(ATA_CMD,0xE7);
	asm volatile("STI");	
}

void ata_read(int lba,uint16_t* buf)
{
	asm("CLI");

	while(!(inb(ATA_STATUS)&DRDY) && (inb(ATA_STATUS)&BSY));

	outb(ATA_DEVICE,0xE0|((lba>>24)&0x0F)); //highest 4 bit and LBA select.
	outb(ATA_SECTOR,1);
	outb(ATA_LBA_LOW,(uint8_t)lba);
	outb(ATA_LBA_MID,(uint8_t)((lba)>>8));
	outb(ATA_LBA_HIGH,(uint8_t)((lba)>>16));
	outb(ATA_CMD,0x20);

	while((inb(ATA_STATUS)&BSY) && !(inb(ATA_STATUS)&DRDY));

	int i;
	for(i=0;i<256;i++){
		buf[i]=inw(ATA_DATA);
	}

	while(inb(ATA_STATUS)&BSY);
	asm("STI");
}
