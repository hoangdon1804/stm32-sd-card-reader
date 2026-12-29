#ifndef SD_SPI_H
#define SD_SPI_H

#include "main.h"

typedef enum { SD_NONE = 0, SD_V1, SD_V2, SD_HC } SD_Type;

uint8_t     SD_Init(void);          /* 1 = OK, 0 = khong co the / loi        */
uint8_t     SD_IsReady(void);       /* 1 = the da khoi tao, san sang doc ghi */
uint8_t     SD_CheckAlive(void);    /* hoi trang thai the (CMD13)            */
uint32_t    SD_GetSectorCount(void);
const char *SD_GetTypeName(void);
uint8_t     SD_ReadBlocks(uint8_t *buf, uint32_t lba, uint32_t count);
uint8_t     SD_WriteBlocks(const uint8_t *buf, uint32_t lba, uint32_t count);

#endif
