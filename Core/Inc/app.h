#ifndef APP_H
#define APP_H

#include "main.h"

void    App_Init(void);
void    App_Loop(void);

/* Goi tu USER_read() cua FatFs: cap nhat LED/man hinh trong luc quet FAT.
   Tra ve 1 neu can huy lan quet (PC vua ghi, ket qua se sai).            */
uint8_t App_DuringScan(void);

/* Goi tu usbd_storage_if.c (trong ngat USB) */
uint8_t App_MediaAvailable(void);
void    App_UsbRead(uint32_t bytes);
void    App_UsbWrite(uint32_t bytes);

#endif
