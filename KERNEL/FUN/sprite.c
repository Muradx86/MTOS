#include "../C/GlobalMemmap.h"
#include "../C/MAllocFree.h"
#define XY(x,y) ((uint16_t)(x)<<8)|((uint8_t)(y)&(0x00FF))
/*
	fmt:
	{x1y1,x2y2,x3y3,...,xnyn}
*/

typedef struct{
	int size;
	uint16_t pix_arr[512]; //Y max=255 X max=255.
}SPfile;
SPfile* sprite1;
volatile uint16_t* vmem=(volatile uint16_t*)VGA_BUF;

uint16_t sp_buf[]={
	XY(10,10),XY(11,10),XY(12,10),XY(13,10),
	XY(10,11),XY(10,12),XY(10,13)
};

uint16_t* make_sprite()
{
	sprite1=(SPfile*)FFMalloc(512);
	sprite1->size=10;
	uint16_t* fptr=(uint16_t*)&(sprite1->pix_arr);

	int i,x=40,y=12;
	for(i=0;i<=sprite1->size*2;i++){
		fptr[i]=(x<<8)|(y&0xFF);
		y++;
		x++;
	}
	return fptr;	
}

void render_sprite(uint16_t sprite_buf,uint8_t color)
{//Packed color with BG and FG.
	uint16_t* rdr_ptr=(uint16_t*)&sp_buf;
	int i,x,y;
	for(i=0;i<(int)sizeof(sprite_buf)-1;i++){
		x=(rdr_ptr[i]>>8)&0xFF;  //Unzip.
		y=(rdr_ptr[i])&0x00FF;
		vmem[80*y+x]=' '|(color<<8);
	}
}

