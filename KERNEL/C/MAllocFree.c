#include "MAllocFree.h"
#include "vga.h"
#include "ExternASM.h"
#include "GlobalMemmap.h"

uint32_t MaxAlloc;

typedef struct Block{
	bool free;
	uint32_t size;
	struct Block* next;
}blk_t __attribute__((aligned(4)));


blk_t* MemStart;
static void FmtBlk(blk_t** Blk,uint32_t request);

void FFHeapInit()
{
	MemStart=(blk_t*)HEAP_START;
	MemStart->free=true;
	MemStart->size=HEAP_END-HEAP_START;
	MemStart->next=NULL;
}

static blk_t* FFFindBlk(uint32_t request)
{
	blk_t* Free=MemStart;
	while(Free){
		if(Free->size>=request&&Free->free){
			FmtBlk(&Free,request);
			return Free;
		}
		Free=Free->next;
	}
	return NULL;
}

static void FmtBlk(blk_t** Blk,uint32_t request)
{//Formats as Heap Pool memory.
	(*Blk)->free=false;
	
	blk_t* NewBlk=(*Blk)+request;

	NewBlk->free=true;
	NewBlk->size=HEAP_END-request-(*Blk)->size;
	NewBlk->next=NULL;
	
	(*Blk)->next=NewBlk;
}

void* FFMalloc(uint32_t request)
{
	blk_t* NewBlk=FFFindBlk(request);
	if(!NewBlk || !request){
		printk("fck\n");
		return NULL;
	}
	return (void*)((void*)NewBlk+sizeof(NewBlk)+16);
}

void* FFCalloc(uint32_t num,uint32_t size)
{
	void* alloc=FFMalloc(num*size);
	if(!alloc || num*size==0)
		return NULL;
	MemSet(alloc,0,num*size);
	return (void*)(alloc+20);
}

void FFFree(void* ptr)
{
	blk_t* RootPtr=(blk_t*)(ptr-20); //Get root access.
	RootPtr->free=true;
	
}
