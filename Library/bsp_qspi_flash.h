#ifndef __SPI_FLASH_H
#define __SPI_FLASH_H

#include "quadspi.h"
#include <stdint.h>

#define sFLASH_ID                         0xEF4019U
#define QSPIHandle hqspi

/* QSPI status codes */
#define QSPI_OK            ((uint8_t)0x00)
#define QSPI_ERROR         ((uint8_t)0x01)
#define QSPI_BUSY          ((uint8_t)0x02)
#define QSPI_NOT_SUPPORTED ((uint8_t)0x04)
#define QSPI_SUSPENDED     ((uint8_t)0x08)

/* STM32 QSPI FlashSize field: log2(32 MB) - 1 */
#define QSPI_FLASH_SIZE            24U
#define QSPI_PAGE_SIZE             256U

/* STM32 Memory mapping MPU config */
#define QSPI_MMAP_BASE_ADDR       0x90000000UL
#define QSPI_CACHE_LINE_SIZE      32UL

typedef struct {
  uint32_t FlashSize;          /*!< Flash size in bytes. */
  uint32_t EraseSectorSize;    /*!< Smallest erase sector size in bytes. */
  uint32_t EraseSectorsNumber; /*!< Number of erasable sectors. */
  uint32_t ProgPageSize;       /*!< Program page size in bytes. */
  uint32_t ProgPagesNumber;    /*!< Number of programmable pages. */
} QSPI_Info;

/* W25Q256JVEIQ geometry */
#define W25Q256JVEIQ_FLASH_SIZE                  0x02000000U
#define W25Q256JVEIQ_BLOCK_SIZE                  0x00010000U
#define W25Q256JVEIQ_SECTOR_SIZE                 0x00001000U
#define W25Q256JVEIQ_PAGE_SIZE                   0x00000100U

#define W25Q256JVEIQ_DUMMY_CYCLES_READ           8U
#define W25Q256JVEIQ_DUMMY_CYCLES_READ_QUAD_OUT  8U
#define W25Q256JVEIQ_DUMMY_CYCLES_READ_QUAD_IO   4U
#define W25Q256JVEIQ_QUAD_IO_MODE_BITS           0xFFU

#define W25Q256JVEIQ_CHIP_ERASE_MAX_TIME         250000U
#define W25Q256JVEIQ_BLOCK_ERASE_MAX_TIME        3000U
#define W25Q256JVEIQ_SECTOR_ERASE_MAX_TIME       800U

/* Reset commands */
#define RESET_ENABLE_CMD                         0x66U
#define RESET_MEMORY_CMD                         0x99U

/* QPI mode commands */
#define ENTER_QPI_MODE_CMD                       0x38U
#define EXIT_QPI_MODE_CMD                        0xFFU

/* Identification commands */
#define READ_ID_CMD                              0x90U
#define DUAL_READ_ID_CMD                         0x92U
#define QUAD_READ_ID_CMD                         0x94U
#define READ_JEDEC_ID_CMD                        0x9FU

/* Read commands used after entering 4-byte address mode */
#define READ_CMD                                 0x03U
#define QUAD_OUTPUT_FAST_READ_CMD                0x6BU
#define QUAD_INOUT_FAST_READ_CMD                 0xEBU

/* Dedicated 4-byte opcodes are kept for reference, but are not used by default. */
#define READ_CMD_4BYTE                           0x13U
#define QUAD_INOUT_FAST_READ_CMD_4BYTE           0xECU

/* Write commands */
#define WRITE_ENABLE_CMD                         0x06U
#define WRITE_DISABLE_CMD                        0x04U

/* Status register commands */
#define READ_STATUS_REG1_CMD                     0x05U
#define READ_STATUS_REG2_CMD                     0x35U
#define READ_STATUS_REG3_CMD                     0x15U
#define WRITE_STATUS_REG1_CMD                    0x01U
#define WRITE_STATUS_REG2_CMD                    0x31U
#define WRITE_STATUS_REG3_CMD                    0x11U

/* Program commands used after entering 4-byte address mode */
#define PAGE_PROG_CMD                            0x02U
#define QUAD_INPUT_PAGE_PROG_CMD                 0x32U

/* Dedicated 4-byte program opcodes are kept for reference, but are not used by default. */
#define QUAD_INPUT_PAGE_PROG_CMD_4BYTE           0x34U
#define PAGE_PROG_CMD_4BYTE                      0x12U

/* Erase commands used after entering 4-byte address mode */
#define SECTOR_ERASE_CMD                         0x20U
#define BLOCK64K_ERASE_CMD                       0xD8U

/* Dedicated 4-byte erase opcodes are kept for reference, but are not used by default. */
#define SECTOR_ERASE_CMD_4BYTE                   0x21U
#define BLOCK64K_ERASE_CMD_4BYTE                 0xDCU
#define CHIP_ERASE_CMD                           0xC7U

#define ENTER_4_BYTE_ADDR_MODE_CMD               0xB7U
#define EXIT_4_BYTE_ADDR_MODE_CMD                0xE9U

/* Status register bits */
#define W25Q256JVEIQ_SR1_BUSY                    ((uint8_t)0x01)
#define W25Q256JVEIQ_SR1_WEL                     ((uint8_t)0x02)
#define W25Q256JVEIQ_SR2_QE                      ((uint8_t)0x02)
#define W25Q256JVEIQ_SR3_ADS                     ((uint8_t)0x01)

void QSPI_FLASH_Init(void);
uint8_t BSP_QSPI_Init(void);
uint8_t BSP_QSPI_Erase_Block(uint32_t BlockAddress);
uint8_t BSP_QSPI_Read(uint8_t* pData, uint32_t ReadAddr, uint32_t Size);
uint8_t BSP_QSPI_FastRead(uint8_t* pData, uint32_t ReadAddr, uint32_t Size);
uint8_t BSP_QSPI_Write(uint8_t* pData, uint32_t WriteAddr, uint32_t Size);
uint8_t BSP_QSPI_QuadWrite(uint8_t* pData, uint32_t WriteAddr, uint32_t Size);
uint8_t BSP_QSPI_Erase_Chip(void);
uint8_t BSP_QSPI_GetStatus(void);
uint8_t BSP_QSPI_GetInfo(QSPI_Info* pInfo);

uint32_t QSPI_FLASH_ReadDeviceID(void);
uint32_t QSPI_FLASH_ReadID(void);
uint32_t QSPI_FLASH_ReadStatusReg(uint8_t reg);
uint32_t QSPI_FLASH_WriteStatusReg(uint8_t reg, uint8_t regvalue);
void QSPI_Set_WP_High(void);
void QSPI_Set_WP_TO_QSPI_IO(void);
void QSPI_FLASH_Wait_Busy(void);
uint32_t QSPI_EnableMemoryMappedMode(void);
void QSPI_InvalidateDCacheRange(uint32_t address, uint32_t size);
uint8_t QSPI_EnterFourBytesAddress(void);
uint8_t QSPI_ResetMemory(void);

#endif /* __SPI_FLASH_H */
