#ifndef ATA
#define ATA
#include <stdint.h>

void ata_write(int lba,uint16_t* buf,int sectorcnt);
void ata_read(int lba,uint16_t* buf);


#endif
