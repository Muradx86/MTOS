#include "../C/MAllocFree.h"
#include "../C/ExternASM.h"
#include "../C/vga.h"
void alloc_test()
{
	char* ptr=(char*)FFMalloc(65);
	printk("hello from test->%u\n",(uint32_t)ptr);
	char* ptr2=(char*)FFMalloc(10);
	printk("second test->%u\n",(uint32_t)ptr2);
	char* ptr3=(char*)FFMalloc(900);
	printk("third test->%u\n",(uint32_t)ptr3);
	char* ptr4=(char*)FFMalloc(1090);
	printk("forth test->%u\n",(uint32_t)ptr4);
	char* ptr5=(char*)FFMalloc(1090);
	printk("fifth test->%u\n",(uint32_t)ptr5);
	FFFree(ptr5);	
	char* ptr6=(char*)FFMalloc(1090);
	printk("sixth test->%u\n",(uint32_t)ptr6);
	char* ptr7=(char*)FFMalloc(1060);
	printk("sixth test->%u\n",(uint32_t)ptr7);
}
