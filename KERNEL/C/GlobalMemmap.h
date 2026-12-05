#ifndef GLOBALMMAP_H
#define GLOBALMMAP_H

#define TIMER 0x40000
#define KERNEL_BASE 0x20000
#define HEAP_START 0x500000
#define HEAP_END 0x900000
#define TMP_IO 0x9000 //Used while booting. Holds RAM amount with kilobytes
#define FLAG_IO_BOOT 0x1000
#define VGA_BUF 0xB8000
#define NULL (void(*))(0)

#endif
