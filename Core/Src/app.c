#include "app.h"
#include "sd_spi.h"
#include "lcd.h"
#include "fatfs.h"
#include "usb_device.h"
#include <stdio.h>
#include <string.h>

extern USBD_HandleTypeDef hUsbDeviceHS;

/* ---- Bien dung chung voi ngat USB ---- */
static volatile uint32_t v_rdBytes, v_wrBytes;      /* tong so byte PC da doc/ghi */
static volatile uint32_t v_rdTick, v_wrTick;
static volatile uint32_t v_wrSeq;                   /* tang moi lan PC ghi        */
static volatile uint8_t  v_fwWriting;               /* firmware dang ghi file     */

/* ---- Trang thai he thong tep ---- */
static uint8_t  s_fsOk, s_needScan, s_scanning, s_vbusOld;
static uint32_t s_scanSeq;
static uint32_t s_totalMB, s_freeMB;
static const char *s_fsName = "-";
static const char *s_msg;                           /* thong bao tam thoi         */
static uint32_t s_msgTick;
static uint32_t s_rdKBs, s_wrKBs;

/* ======================= Ham goi tu ngat USB ============================= */
uint8_t App_MediaAvailable(void) { return SD_IsReady() && !v_fwWriting; }

void App_UsbRead(uint32_t bytes)
{
  v_rdBytes += bytes;
  v_rdTick = HAL_GetTick();
}

void App_UsbWrite(uint32_t bytes)
{
  v_wrBytes += bytes;
  v_wrTick = HAL_GetTick();
  v_wrSeq++;
}

/* ======================= Trang thai ======================================= */
static uint8_t CablePlugged(void)
{
  return HAL_GPIO_ReadPin(USB_VBUS_GPIO_Port, USB_VBUS_Pin) == GPIO_PIN_SET;
}

static uint8_t Reading(void) { return v_rdBytes && (HAL_GetTick() - v_rdTick) < 300U; }
static uint8_t Writing(void) { return v_wrBytes && (HAL_GetTick() - v_wrTick) < 300U; }

static void Notify(const char *msg) { s_msg = msg; s_msgTick = HAL_GetTick(); }

/* ======================= Giao dien ======================================== */
/* In 1 dong 20 ky tu; chi ve lai khi noi dung thay doi -> khong nhap nhay */
static void Line(uint8_t id, uint16_t y, uint16_t color, const char *text)
{
  static char     old[10][21];
  static uint16_t oldColor[10];
  char now[21];

  snprintf(now, sizeof(now), "%-20.20s", text);
  if (strcmp(now, old[id]) == 0 && color == oldColor[id]) { return; }
  strcpy(old[id], now);
  oldColor[id] = color;
  LCD_Text(0, y, now, color, C_BLACK);
}

static void FormatSize(char *out, size_t n, const char *label, uint32_t mb)
{
  if (!s_fsOk) {
    snprintf(out, n, "%s --", label);
  } else if (mb >= 1024U) {
    snprintf(out, n, "%s %lu.%02lu GB", label, (unsigned long)(mb / 1024U),
             (unsigned long)((mb % 1024U) * 100U / 1024U));
  } else {
    snprintf(out, n, "%s %lu MB", label, (unsigned long)mb);
  }
}

static void DrawFrame(void)
{
  LCD_Fill(0, 0, LCD_W, 32, C_BLUE);
  LCD_Text(36, 8, "SD CARD READER", C_WHITE, C_BLUE);
  LCD_Fill(0, 190, LCD_W, 2, C_GRAY);
}

static void DrawBar(uint32_t percent)
{
  static uint32_t old = 0xFFFFFFFFU;
  uint16_t w = (uint16_t)(percent * 236U / 100U);

  if (percent == old) { return; }
  old = percent;
  LCD_Fill(0, 146, LCD_W, 16, C_GRAY);
  LCD_Fill(2, 148, w, 12, (percent >= 90U) ? C_RED : C_GREEN);
}

static void DrawUI(void)
{
  char     t[40];
  uint32_t used = s_totalMB - s_freeMB;
  uint32_t pct  = (s_fsOk && s_totalMB) ? (uint32_t)((uint64_t)used * 100U / s_totalMB) : 0U;

  snprintf(t, sizeof(t), "The:     %s", SD_IsReady() ? SD_GetTypeName() : "KHONG CO");
  Line(0, 42, SD_IsReady() ? C_WHITE : C_RED, t);
  snprintf(t, sizeof(t), "He tep:  %s", s_fsName);
  Line(1, 62, C_WHITE, t);
  FormatSize(t, sizeof(t), "Tong:   ", s_totalMB);  Line(2, 82,  C_CYAN,   t);
  FormatSize(t, sizeof(t), "Da dung:", used);       Line(3, 102, C_YELLOW, t);
  FormatSize(t, sizeof(t), "Con lai:", s_freeMB);   Line(4, 122, C_GREEN,  t);
  DrawBar(pct);
  snprintf(t, sizeof(t), "Da dung %lu%%", (unsigned long)pct);
  Line(5, 168, C_WHITE, t);

  if (!CablePlugged())                                       { Line(6, 202, C_WHITE,  "USB: Chua cam cap"); }
  else if (hUsbDeviceHS.dev_state == USBD_STATE_CONFIGURED)  { Line(6, 202, C_GREEN,  "USB: Da ket noi PC"); }
  else                                                       { Line(6, 202, C_YELLOW, "USB: Dang cho PC"); }

  if (s_msg && (HAL_GetTick() - s_msgTick) < 2000U) { Line(7, 226, C_YELLOW, s_msg); }
  else if (!SD_IsReady())   { Line(7, 226, C_RED,    "TT:  CHO CAM THE"); }
  else if (Writing())       { Line(7, 226, C_RED,    "TT:  DANG GHI"); }
  else if (Reading())       { Line(7, 226, C_GREEN,  "TT:  DANG DOC"); }
  else if (s_scanning)      { Line(7, 226, C_YELLOW, "TT:  DANG TINH..."); }
  else if (!s_fsOk)         { Line(7, 226, C_RED,    "TT:  CAN FORMAT FAT"); }
  else                      { Line(7, 226, C_WHITE,  "TT:  SAN SANG"); }

  snprintf(t, sizeof(t), "Doc: %lu KB/s", (unsigned long)s_rdKBs);  Line(8, 250, C_WHITE, t);
  snprintf(t, sizeof(t), "Ghi: %lu KB/s", (unsigned long)s_wrKBs);  Line(9, 270, C_WHITE, t);
}

static void Refresh(void)
{
  static uint32_t tUI, tSpeed, rdOld, wrOld;
  uint32_t now = HAL_GetTick(), dt = now - tSpeed, rd, wr;

  HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, Reading() ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LED_RED_GPIO_Port,   LED_RED_Pin,   Writing() ? GPIO_PIN_SET : GPIO_PIN_RESET);

  if (dt >= 1000U) {
    rd = v_rdBytes; wr = v_wrBytes;
    s_rdKBs = (rd - rdOld) / 1024U * 1000U / dt;
    s_wrKBs = (wr - wrOld) / 1024U * 1000U / dt;
    rdOld = rd; wrOld = wr; tSpeed = now;
  }
  if (now - tUI >= 200U) { tUI = now; DrawUI(); }
}

/* ======================= FATFS ============================================ */
/* Mount lai va dem cluster trong. Chi DOC the nen an toan khi PC dang dung. */
static void ScanVolume(void)
{
  FATFS  *fs;
  DWORD   freeClst;
  FRESULT fr;

  s_needScan = 0;
  s_scanSeq  = v_wrSeq;
  s_scanning = 1;
  DrawUI();

  fr = f_mount(&USERFatFS, USERPath, 1);
  if (fr == FR_OK) {
    USERFatFS.free_clst = 0xFFFFFFFFU;      /* khong tin FSInfo, buoc dem lai */
    fr = f_getfree(USERPath, &freeClst, &fs);
  }
  s_scanning = 0;

  if (s_scanSeq != v_wrSeq) {               /* PC vua ghi: lat nua quet lai   */
    s_needScan = 1;
    return;
  }
  s_fsOk = (fr == FR_OK);
  if (s_fsOk) {
    s_totalMB = (uint32_t)((uint64_t)(fs->n_fatent - 2U) * fs->csize / 2048U);
    s_freeMB  = (uint32_t)((uint64_t)freeClst * fs->csize / 2048U);
    s_fsName  = (fs->fs_type == FS_FAT32) ? "FAT32" : (fs->fs_type == FS_FAT16) ? "FAT16" : "FAT12";
  } else {
    s_totalMB = s_freeMB = 0;
    s_fsName  = (fr == FR_NO_FILESYSTEM) ? "KHONG PHAI FAT" : "LOI DOC";
  }
  printf("[FS] fr=%d, %s, tong %lu MB, trong %lu MB\r\n", (int)fr, s_fsName,
         (unsigned long)s_totalMB, (unsigned long)s_freeMB);
}

uint8_t App_DuringScan(void)
{
  if (!s_scanning) { return 0; }
  Refresh();
  return s_scanSeq != v_wrSeq;
}

/* Ghi them 1 dong vao LOG.TXT. Chi goi khi KHONG cam cap USB. */
static void WriteLog(void)
{
  static uint32_t n;
  char    line[48];
  UINT    bw = 0;
  int     len;
  FRESULT fr;

  v_fwWriting = 1;                          /* PC thay "chua co dia" luc nay */
  fr = f_open(&USERFile, "LOG.TXT", FA_OPEN_ALWAYS | FA_WRITE);
  if (fr == FR_OK) {
    fr = f_lseek(&USERFile, f_size(&USERFile));
    if (fr == FR_OK) {
      len = snprintf(line, sizeof(line), "Lan %lu, t = %lu ms\r\n",
                     (unsigned long)++n, (unsigned long)HAL_GetTick());
      fr = f_write(&USERFile, line, (UINT)len, &bw);
      if (fr == FR_OK && bw != (UINT)len) { fr = FR_DENIED; }   /* the day */
    }
    if (f_close(&USERFile) != FR_OK && fr == FR_OK) { fr = FR_DISK_ERR; }
  }
  v_fwWriting = 0;
  printf("[LOG] fr=%d\r\n", (int)fr);
  Notify(fr == FR_OK ? "DA GHI LOG.TXT" : "LOI GHI LOG.TXT");
  s_needScan = 1;
}

/* ======================= Chuong trinh chinh ================================ */
void App_Init(void)
{
  LCD_Init();
  DrawFrame();
  printf("\r\n[APP] SD card reader khoi dong\r\n");
}

static void PollCard(void)
{
  static uint32_t t;

  if (HAL_GetTick() - t < 500U) { return; }
  t = HAL_GetTick();

  if (SD_IsReady() && SD_CheckAlive()) { return; }
  /* Khong co the, hoac the vua bi rut */
  s_fsOk = 0; s_totalMB = s_freeMB = 0; s_fsName = "-";
  if (SD_Init()) {
    printf("[SD] %s, %lu sector\r\n", SD_GetTypeName(), (unsigned long)SD_GetSectorCount());
    s_needScan = 1;
  }
}

static void PollButton(void)
{
  static uint8_t  old;
  static uint32_t t;
  uint8_t now = HAL_GPIO_ReadPin(BTN_GPIO_Port, BTN_Pin) == GPIO_PIN_SET;

  if (now == old || HAL_GetTick() - t < 50U) { return; }    /* chong doi */
  old = now; t = HAL_GetTick();
  if (!now) { return; }

  if (CablePlugged())   { Notify("RUT CAP USB TRUOC"); }
  else if (!s_fsOk)     { Notify("CHUA CO THE FAT"); }
  else if (s_needScan)  { Notify("DANG BAN, THU LAI"); }
  else                  { WriteLog(); }
}

void App_Loop(void)
{
  uint8_t vbus = CablePlugged();

  PollCard();

  /* Vua rut cap: PC co the da ghi truoc do -> mount lai truoc khi ghi log */
  if (s_vbusOld && !vbus) { s_needScan = 1; }
  s_vbusOld = vbus;

  if (s_scanSeq != v_wrSeq) { s_needScan = 1; }
  PollButton();
  if (s_needScan && SD_IsReady() && (v_wrSeq == 0 || HAL_GetTick() - v_wrTick > 1500U)) {
    ScanVolume();
  }
  Refresh();
}
