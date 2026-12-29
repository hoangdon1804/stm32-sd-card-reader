/* Driver the nho SD o che do SPI (SPI4: PE2=SCK, PE5=MISO, PE6=MOSI, PE4=CS) */
#include "sd_spi.h"
#include <string.h>

extern SPI_HandleTypeDef hspi4;

/* APB2 = 84 MHz. Khoi tao the phai <= 400 kHz: 84/256 = 328 kHz.
   Khi chay: 84/8 = 10.5 MHz. Neu day dai/loi thi doi thanh _16 hoac _32.   */
#define SD_SPEED_INIT   SPI_BAUDRATEPRESCALER_256
#define SD_SPEED_RUN    SPI_BAUDRATEPRESCALER_8

#define CMD0    0U      /* GO_IDLE_STATE        */
#define CMD8    8U      /* SEND_IF_COND         */
#define CMD9    9U      /* SEND_CSD             */
#define CMD12   12U     /* STOP_TRANSMISSION    */
#define CMD13   13U     /* SEND_STATUS          */
#define CMD16   16U     /* SET_BLOCKLEN         */
#define CMD17   17U     /* READ_SINGLE_BLOCK    */
#define CMD18   18U     /* READ_MULTIPLE_BLOCK  */
#define CMD24   24U     /* WRITE_BLOCK          */
#define CMD25   25U     /* WRITE_MULTIPLE_BLOCK */
#define CMD55   55U     /* APP_CMD              */
#define CMD58   58U     /* READ_OCR             */
#define ACMD41  41U     /* SD_SEND_OP_COND      */

#define SECTOR  512U

static volatile uint8_t  s_ready   = 0;
static SD_Type           s_type    = SD_NONE;
static uint32_t          s_sectors = 0;
static uint8_t           s_ff[SECTOR];          /* toan 0xFF, phat ra khi doc */
static uint8_t           s_trash[SECTOR];       /* noi vut du lieu nhan ve    */

/* ---- Khoa bus: main loop va ngat USB cung dung SPI4 ---------------------- */
static uint32_t Lock(void)
{
  uint32_t was_on = NVIC_GetEnableIRQ(OTG_HS_IRQn);
  HAL_NVIC_DisableIRQ(OTG_HS_IRQn);
  return was_on;
}

static void Unlock(uint32_t was_on)
{
  if (was_on) { HAL_NVIC_EnableIRQ(OTG_HS_IRQn); }
}

/* ---- Tang SPI ------------------------------------------------------------ */
static void SetSpeed(uint32_t prescaler)
{
  __HAL_SPI_DISABLE(&hspi4);
  MODIFY_REG(hspi4.Instance->CR1, SPI_CR1_BR, prescaler);
}

static uint8_t Xfer(uint8_t tx)
{
  uint8_t rx = 0xFF;
  HAL_SPI_TransmitReceive(&hspi4, &tx, &rx, 1, 10);
  return rx;
}

static void Select(void)
{
  HAL_GPIO_WritePin(SD_CS_GPIO_Port, SD_CS_Pin, GPIO_PIN_RESET);
}

static void Deselect(void)
{
  HAL_GPIO_WritePin(SD_CS_GPIO_Port, SD_CS_Pin, GPIO_PIN_SET);
  Xfer(0xFF);                       /* 8 xung clock de the nha duong MISO */
}

static uint8_t WaitReady(uint32_t ms)
{
  uint32_t t0 = HAL_GetTick();
  do {
    if (Xfer(0xFF) == 0xFF) { return 1; }
  } while ((HAL_GetTick() - t0) < ms);
  return 0;
}

/* Gui 1 lenh, tra ve R1. 0xFF nghia la the khong tra loi. */
static uint8_t SendCmd(uint8_t cmd, uint32_t arg)
{
  uint8_t frame[6], r1, i;

  if (cmd != CMD0 && cmd != CMD12 && !WaitReady(500)) { return 0xFF; }

  frame[0] = 0x40U | cmd;
  frame[1] = (uint8_t)(arg >> 24);
  frame[2] = (uint8_t)(arg >> 16);
  frame[3] = (uint8_t)(arg >> 8);
  frame[4] = (uint8_t)arg;
  frame[5] = (cmd == CMD0) ? 0x95U : (cmd == CMD8) ? 0x87U : 0x01U;
  for (i = 0; i < 6; i++) { Xfer(frame[i]); }

  if (cmd == CMD12) { Xfer(0xFF); } /* bo qua 1 stuff byte */

  for (i = 0; i < 10; i++) {
    r1 = Xfer(0xFF);
    if ((r1 & 0x80U) == 0U) { return r1; }
  }
  return 0xFF;
}

static uint8_t SendAcmd(uint8_t acmd, uint32_t arg)
{
  uint8_t r1 = SendCmd(CMD55, 0);
  return (r1 > 1U) ? r1 : SendCmd(acmd, arg);
}

static uint8_t RecvData(uint8_t *buf, uint16_t len)
{
  uint8_t  token;
  uint32_t t0 = HAL_GetTick();

  do { token = Xfer(0xFF); } while (token == 0xFFU && (HAL_GetTick() - t0) < 200U);
  if (token != 0xFEU) { return 0; }

  if (HAL_SPI_TransmitReceive(&hspi4, s_ff, buf, len, 100) != HAL_OK) { return 0; }
  Xfer(0xFF); Xfer(0xFF);           /* CRC16, bo qua */
  return 1;
}

static uint8_t SendData(const uint8_t *buf, uint8_t token)
{
  if (!WaitReady(500)) { return 0; }
  Xfer(token);
  if (HAL_SPI_TransmitReceive(&hspi4, (uint8_t *)buf, s_trash, SECTOR, 100) != HAL_OK) { return 0; }
  Xfer(0xFF); Xfer(0xFF);           /* CRC gia */
  return ((Xfer(0xFF) & 0x1FU) == 0x05U);   /* 0x05 = data accepted */
}

/* ---- Khoi tao the -------------------------------------------------------- */
static uint32_t ReadCapacity(void)
{
  uint8_t  csd[16];
  uint32_t c_size, mult, blen;

  if (SendCmd(CMD9, 0) != 0 || !RecvData(csd, 16)) { return 0; }

  if ((csd[0] >> 6) == 1U) {        /* CSD v2: SDHC/SDXC */
    c_size = ((uint32_t)(csd[7] & 0x3FU) << 16) | ((uint32_t)csd[8] << 8) | csd[9];
    return (c_size + 1U) * 1024U;
  }
  c_size = ((uint32_t)(csd[6] & 0x03U) << 10) | ((uint32_t)csd[7] << 2) | (csd[8] >> 6);
  mult   = ((uint32_t)(csd[9] & 0x03U) << 1) | (csd[10] >> 7);
  blen   = csd[5] & 0x0FU;
  return (c_size + 1U) << (mult + 2U + blen - 9U);
}

/* Trong luc khoi tao s_ready = 0 nen ngat USB khong dung den SPI4:
   khong can Lock(), USB van tra loi PC binh thuong ("chua co the").        */
uint8_t SD_Init(void)
{
  uint8_t  i, r1 = 0xFF, ocr[4];
  uint32_t t0;
  SD_Type  type = SD_NONE;

  s_ready = 0;
  s_sectors = 0;
  s_type = SD_NONE;
  memset(s_ff, 0xFF, sizeof(s_ff));

  SetSpeed(SD_SPEED_INIT);
  HAL_GPIO_WritePin(SD_CS_GPIO_Port, SD_CS_Pin, GPIO_PIN_SET);
  for (i = 0; i < 10; i++) { Xfer(0xFF); }      /* >= 74 xung, CS = 1 */

  Select();
  for (i = 0; i < 10 && r1 != 0x01U; i++) { r1 = SendCmd(CMD0, 0); }
  if (r1 != 0x01U) { Deselect(); return 0; }    /* khong co the */

  t0 = HAL_GetTick();
  if (SendCmd(CMD8, 0x1AA) == 0x01U) {          /* the SD v2 tro len */
    for (i = 0; i < 4; i++) { ocr[i] = Xfer(0xFF); }
    if (ocr[2] == 0x01U && ocr[3] == 0xAAU) {
      do { r1 = SendAcmd(ACMD41, 0x40000000U); }
      while (r1 != 0 && (HAL_GetTick() - t0) < 1000U);
      if (r1 == 0 && SendCmd(CMD58, 0) == 0) {
        for (i = 0; i < 4; i++) { ocr[i] = Xfer(0xFF); }
        type = (ocr[0] & 0x40U) ? SD_HC : SD_V2;
      }
    }
  } else {                                      /* the SD v1 */
    do { r1 = SendAcmd(ACMD41, 0); }
    while (r1 != 0 && (HAL_GetTick() - t0) < 1000U);
    if (r1 == 0) { type = SD_V1; }
  }

  if (type != SD_NONE && type != SD_HC && SendCmd(CMD16, SECTOR) != 0) { type = SD_NONE; }
  if (type != SD_NONE) { s_sectors = ReadCapacity(); }
  Deselect();
  SetSpeed(SD_SPEED_RUN);

  if (type == SD_NONE || s_sectors == 0) { return 0; }
  s_type  = type;
  s_ready = 1;                                  /* dat cuoi cung */
  return 1;
}

uint8_t  SD_IsReady(void)        { return s_ready; }
uint32_t SD_GetSectorCount(void) { return s_ready ? s_sectors : 0U; }

const char *SD_GetTypeName(void)
{
  if (!s_ready) { return "KHONG CO THE"; }
  if (s_type == SD_HC) { return (s_sectors > 67108864U) ? "SDXC" : "SDHC"; }
  return "SDSC";
}

uint8_t SD_CheckAlive(void)
{
  uint32_t k;
  uint8_t  r1, r2;

  if (!s_ready) { return 0; }
  k = Lock();
  Select();
  r1 = SendCmd(CMD13, 0);
  r2 = Xfer(0xFF);
  Deselect();
  if (r1 != 0 || r2 == 0xFFU) { s_ready = 0; }
  Unlock(k);
  return s_ready;
}

/* ---- Doc / ghi khoi 512 byte ---------------------------------------------- */
static uint8_t ReadOnce(uint8_t *buf, uint32_t addr, uint32_t count)
{
  uint8_t ok = 0;

  Select();
  if (count == 1U) {
    ok = (SendCmd(CMD17, addr) == 0) && RecvData(buf, SECTOR);
  } else if (SendCmd(CMD18, addr) == 0) {
    ok = 1;
    while (count-- && ok) { ok = RecvData(buf, SECTOR); buf += SECTOR; }
    SendCmd(CMD12, 0);
  }
  Deselect();
  return ok;
}

static uint8_t WriteOnce(const uint8_t *buf, uint32_t addr, uint32_t count)
{
  uint8_t ok = 0;

  Select();
  if (count == 1U) {
    ok = (SendCmd(CMD24, addr) == 0) && SendData(buf, 0xFE);
  } else if (SendCmd(CMD25, addr) == 0) {
    ok = 1;
    while (count-- && ok) { ok = SendData(buf, 0xFC); buf += SECTOR; }
    if (!WaitReady(500)) { ok = 0; }
    Xfer(0xFD);                                 /* stop token */
    Xfer(0xFF);
  }
  if (ok) { ok = WaitReady(500); }              /* cho the ghi xong */
  if (ok) { ok = (SendCmd(CMD13, 0) == 0) && (Xfer(0xFF) == 0); }
  Deselect();
  return ok;
}

uint8_t SD_ReadBlocks(uint8_t *buf, uint32_t lba, uint32_t count)
{
  uint32_t k, addr;
  uint8_t  ok = 0, tries;

  if (count == 0U) { return 0; }
  k = Lock();
  if (s_ready && lba < s_sectors && count <= s_sectors - lba) {
    addr = (s_type == SD_HC) ? lba : lba * SECTOR;   /* SDSC dia chi theo byte */
    for (tries = 0; tries < 3 && !ok; tries++) { ok = ReadOnce(buf, addr, count); }
    if (!ok) { s_ready = 0; }                   /* main loop se khoi tao lai */
  }
  Unlock(k);
  return ok;
}

uint8_t SD_WriteBlocks(const uint8_t *buf, uint32_t lba, uint32_t count)
{
  uint32_t k, addr;
  uint8_t  ok = 0, tries;

  if (count == 0U) { return 0; }
  k = Lock();
  if (s_ready && lba < s_sectors && count <= s_sectors - lba) {
    addr = (s_type == SD_HC) ? lba : lba * SECTOR;
    for (tries = 0; tries < 3 && !ok; tries++) { ok = WriteOnce(buf, addr, count); }
    if (!ok) { s_ready = 0; }
  }
  Unlock(k);
  return ok;
}
