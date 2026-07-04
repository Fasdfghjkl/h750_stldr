/**
  ******************************************************************************
  * @file    bsp_qspi_flash.c
  * @author  fire
  * @version V1.0
  * @date    2015-xx-xx
  * @brief   QSPI flash BSP for STM32H7 and W25Q256JVEIQ.
  ******************************************************************************
  * @attention
  *
  * Board: Wildfire STM32H743 development board
  * Forum: http://www.firebbs.cn
  * Store: http://firestm32.taobao.com
  *
  ******************************************************************************
  */

#include <string.h>

#include "bsp_qspi_flash.h"

#define QSPI_DIAG(value)     ((void)0)
#define QSPI_DIAG2(value)    ((void)0)

static void QSPI_CommandDefaults(QSPI_CommandTypeDef *s_command);
static uint8_t QSPI_EnableQuadMode(void);
static uint8_t QSPI_ReadStatusRegister(uint8_t reg, uint8_t *value);
static uint8_t QSPI_WriteStatusRegister(uint8_t reg, uint8_t value);
static uint8_t QSPI_WriteEnable(void);
static uint8_t QSPI_AutoPollingMemReady(uint32_t Timeout);
static uint8_t QSPI_CheckWriteAccepted(void);

static void QSPI_CommandDefaults(QSPI_CommandTypeDef *s_command)
{
  memset(s_command, 0, sizeof(*s_command));
  s_command->InstructionMode   = QSPI_INSTRUCTION_1_LINE;
  s_command->AddressMode       = QSPI_ADDRESS_NONE;
  s_command->AddressSize       = QSPI_ADDRESS_32_BITS;
  s_command->AlternateByteMode = QSPI_ALTERNATE_BYTES_NONE;
  s_command->AlternateBytesSize = QSPI_ALTERNATE_BYTES_8_BITS;
  s_command->DataMode          = QSPI_DATA_NONE;
  s_command->DummyCycles       = 0;
  s_command->DdrMode           = QSPI_DDR_MODE_DISABLE;
  s_command->DdrHoldHalfCycle  = QSPI_DDR_HHC_ANALOG_DELAY;
  s_command->SIOOMode          = QSPI_SIOO_INST_EVERY_CMD;
}

/**
  * @brief  Initialize the flash chip after CubeMX has initialized QSPI.
  */
void QSPI_FLASH_Init(void)
{
  BSP_QSPI_Init();
}

/**
  * @brief  Enable memory-mapped Quad I/O reads.
  * @retval QSPI status.
  */
uint32_t QSPI_EnableMemoryMappedMode(void)
{
  QSPI_CommandTypeDef s_command;
  QSPI_MemoryMappedTypeDef s_mem_mapped_cfg;

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction       = QUAD_INOUT_FAST_READ_CMD;
  s_command.AddressMode       = QSPI_ADDRESS_4_LINES;
  s_command.AddressSize       = QSPI_ADDRESS_32_BITS;
  s_command.AlternateByteMode = QSPI_ALTERNATE_BYTES_4_LINES;
  s_command.AlternateBytesSize = QSPI_ALTERNATE_BYTES_8_BITS;
  s_command.AlternateBytes    = W25Q256JVEIQ_QUAD_IO_MODE_BITS;
  s_command.DataMode          = QSPI_DATA_4_LINES;
  s_command.DummyCycles       = W25Q256JVEIQ_DUMMY_CYCLES_READ_QUAD_IO;

  s_mem_mapped_cfg.TimeOutActivation = QSPI_TIMEOUT_COUNTER_DISABLE;
  s_mem_mapped_cfg.TimeOutPeriod = 0;

  if (HAL_QSPI_MemoryMapped(&QSPIHandle, &s_command, &s_mem_mapped_cfg) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  return QSPI_OK;
}

/**
  * @brief  Memory-mapped catch edit.
  * @retval None.
  */
void QSPI_InvalidateDCacheRange(uint32_t address, uint32_t size)
{
	uint32_t start_addr;
	uint32_t end_addr;

	if(size == 0U) {
		return;
	}

	start_addr = address & ~(QSPI_CACHE_LINE_SIZE - 1UL);
	end_addr = (address + size + QSPI_CACHE_LINE_SIZE - 1UL) & ~(QSPI_CACHE_LINE_SIZE - 1UL);
	SCB_InvalidateDCache_by_Addr((uint32_t *)start_addr, (int32_t)(end_addr - start_addr));
}

/**
  * @brief  Enter 4-byte address mode.
  * @retval QSPI status.
  */
uint8_t QSPI_EnterFourBytesAddress(void)
{
  QSPI_CommandTypeDef s_command;
  uint8_t status_reg3;

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = ENTER_4_BYTE_ADDR_MODE_CMD;

  if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  if (QSPI_AutoPollingMemReady(HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if (QSPI_ReadStatusRegister(3U, &status_reg3) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if ((status_reg3 & W25Q256JVEIQ_SR3_ADS) == 0U)
  {
    return QSPI_ERROR;
  }

  return QSPI_OK;
}

/**
  * @brief  Initialize the W25Q256JVEIQ.
  * @retval QSPI status.
  */
uint8_t BSP_QSPI_Init(void)
{
  QSPI_DIAG(0x11000001U);
  if (QSPI_ResetMemory() != QSPI_OK)
  {	
    return QSPI_ERROR;
  }

  QSPI_DIAG(0x11000002U);
  if (QSPI_EnableQuadMode() != QSPI_OK)
  {	
    return QSPI_ERROR;
  }

  QSPI_DIAG(0x11000003U);
  if (QSPI_EnterFourBytesAddress() != QSPI_OK)
  {
    return QSPI_ERROR;
  }
  
  QSPI_DIAG(0x11000004U);
  return QSPI_OK;
}

/**
  * @brief  Read data with standard SPI read in 4-byte address mode.
  * @param  pData: destination buffer.
  * @param  ReadAddr: start address.
  * @param  Size: byte count.
  * @retval QSPI status.
  */
uint8_t BSP_QSPI_Read(uint8_t* pData, uint32_t ReadAddr, uint32_t Size)
{
  QSPI_CommandTypeDef s_command;

  if (Size == 0U)
  {
    return QSPI_OK;
  }

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = READ_CMD;
  s_command.AddressMode = QSPI_ADDRESS_1_LINE;
  s_command.AddressSize = QSPI_ADDRESS_32_BITS;
  s_command.Address = ReadAddr;
  s_command.DataMode = QSPI_DATA_1_LINE;
  s_command.DummyCycles = 0U;
  s_command.NbData = Size;

  if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  if (HAL_QSPI_Receive(&QSPIHandle, pData, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  return QSPI_OK;
}

/**
  * @brief  Read data with the standard Quad I/O fast read command in 4-byte address mode.
  * @param  pData: destination buffer.
  * @param  ReadAddr: start address.
  * @param  Size: byte count.
  * @retval QSPI status.
  */
uint8_t BSP_QSPI_FastRead(uint8_t* pData, uint32_t ReadAddr, uint32_t Size)
{
  QSPI_CommandTypeDef s_command;

  if (Size == 0U)
  {
    return QSPI_OK;
  }

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = QUAD_OUTPUT_FAST_READ_CMD;
  s_command.AddressMode = QSPI_ADDRESS_1_LINE;
  s_command.AddressSize = QSPI_ADDRESS_32_BITS;
  s_command.Address = ReadAddr;
  s_command.DataMode = QSPI_DATA_4_LINES;
  s_command.DummyCycles = W25Q256JVEIQ_DUMMY_CYCLES_READ_QUAD_OUT;
  s_command.NbData = Size;

  if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  if (HAL_QSPI_Receive(&QSPIHandle, pData, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  return QSPI_OK;
}

/**
  * @brief  Program data page by page.
  * @param  pData: source buffer.
  * @param  WriteAddr: start address.
  * @param  Size: byte count.
  * @retval QSPI status.
  */
uint8_t BSP_QSPI_Write(uint8_t* pData, uint32_t WriteAddr, uint32_t Size)
{
  QSPI_CommandTypeDef s_command;
  uint32_t current_addr;
  uint32_t current_size;
  uint32_t end_addr;

  if (Size == 0U)
  {
    return QSPI_OK;
  }

  current_addr = 0U;
  while (current_addr <= WriteAddr)
  {
    current_addr += W25Q256JVEIQ_PAGE_SIZE;
  }
  current_size = current_addr - WriteAddr;

  if (current_size > Size)
  {
    current_size = Size;
  }

  current_addr = WriteAddr;
  end_addr = WriteAddr + Size;

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = PAGE_PROG_CMD;
  s_command.AddressMode = QSPI_ADDRESS_1_LINE;
  s_command.AddressSize = QSPI_ADDRESS_32_BITS;
  s_command.DataMode = QSPI_DATA_1_LINE;

  do
  {
    s_command.Address = current_addr;
    s_command.NbData = current_size;

    if (QSPI_WriteEnable() != QSPI_OK)
    {
      return QSPI_ERROR;
    }

    if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
    {
      return QSPI_ERROR;
    }

    if (HAL_QSPI_Transmit(&QSPIHandle, pData, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
    {
      return QSPI_ERROR;
    }

    if (QSPI_AutoPollingMemReady(HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != QSPI_OK)
    {
      return QSPI_ERROR;
    }

    if (QSPI_CheckWriteAccepted() != QSPI_OK)
    {
      return QSPI_ERROR;
    }

    current_addr += current_size;
    pData += current_size;
    current_size = ((current_addr + W25Q256JVEIQ_PAGE_SIZE) > end_addr) ?
                   (end_addr - current_addr) : W25Q256JVEIQ_PAGE_SIZE;
  } while (current_addr < end_addr);

  return QSPI_OK;
}

/**
  * @brief  Program data page by page with Quad Input Page Program.
  * @param  pData: source buffer.
  * @param  WriteAddr: start address.
  * @param  Size: byte count.
  * @retval QSPI status.
  */
uint8_t BSP_QSPI_QuadWrite(uint8_t* pData, uint32_t WriteAddr, uint32_t Size)
{
  QSPI_CommandTypeDef s_command;
  uint32_t current_addr;
  uint32_t current_size;
  uint32_t end_addr;

  if (Size == 0U)
  {
    return QSPI_OK;
  }

  current_addr = 0U;
  while (current_addr <= WriteAddr)
  {
    current_addr += W25Q256JVEIQ_PAGE_SIZE;
  }
  current_size = current_addr - WriteAddr;

  if (current_size > Size)
  {
    current_size = Size;
  }

  current_addr = WriteAddr;
  end_addr = WriteAddr + Size;

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = QUAD_INPUT_PAGE_PROG_CMD;
  s_command.AddressMode = QSPI_ADDRESS_1_LINE;
  s_command.AddressSize = QSPI_ADDRESS_32_BITS;
  s_command.DataMode = QSPI_DATA_4_LINES;

  do
  {
    s_command.Address = current_addr;
    s_command.NbData = current_size;

    if (QSPI_WriteEnable() != QSPI_OK)
    {
      return QSPI_ERROR;
    }

    if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
    {
      return QSPI_ERROR;
    }

    if (HAL_QSPI_Transmit(&QSPIHandle, pData, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
    {
      return QSPI_ERROR;
    }

    if (QSPI_AutoPollingMemReady(HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != QSPI_OK)
    {
      return QSPI_ERROR;
    }

    if (QSPI_CheckWriteAccepted() != QSPI_OK)
    {
      return QSPI_ERROR;
    }

    current_addr += current_size;
    pData += current_size;
    current_size = ((current_addr + W25Q256JVEIQ_PAGE_SIZE) > end_addr) ?
                   (end_addr - current_addr) : W25Q256JVEIQ_PAGE_SIZE;
  } while (current_addr < end_addr);

  return QSPI_OK;
}

/**
  * @brief  Erase one 4 KB sector.
  * @param  BlockAddress: sector address.
  * @retval QSPI status.
  */
uint8_t BSP_QSPI_Erase_Block(uint32_t BlockAddress)
{
  QSPI_CommandTypeDef s_command;

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = SECTOR_ERASE_CMD;
  s_command.AddressMode = QSPI_ADDRESS_1_LINE;
  s_command.AddressSize = QSPI_ADDRESS_32_BITS;
  s_command.Address = BlockAddress;

  if (QSPI_WriteEnable() != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  if (QSPI_AutoPollingMemReady(W25Q256JVEIQ_SECTOR_ERASE_MAX_TIME) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if (QSPI_CheckWriteAccepted() != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  return QSPI_OK;
}

/**
  * @brief  Erase the whole flash chip.
  * @retval QSPI status.
  */
uint8_t BSP_QSPI_Erase_Chip(void)
{
  QSPI_CommandTypeDef s_command;

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = CHIP_ERASE_CMD;

  if (QSPI_WriteEnable() != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  if (QSPI_AutoPollingMemReady(W25Q256JVEIQ_CHIP_ERASE_MAX_TIME) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if (QSPI_CheckWriteAccepted() != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  return QSPI_OK;
}

/**
  * @brief  Read the flash busy state.
  * @retval QSPI status.
  */
uint8_t BSP_QSPI_GetStatus(void)
{
  uint8_t reg;

  if (QSPI_ReadStatusRegister(1U, &reg) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if ((reg & W25Q256JVEIQ_SR1_BUSY) != 0U)
  {
    return QSPI_BUSY;
  }

  return QSPI_OK;
}

/**
  * @brief  Return W25Q256JVEIQ geometry.
  * @param  pInfo: destination info structure.
  * @retval QSPI status.
  */
uint8_t BSP_QSPI_GetInfo(QSPI_Info* pInfo)
{
  pInfo->FlashSize = W25Q256JVEIQ_FLASH_SIZE;
  pInfo->EraseSectorSize = W25Q256JVEIQ_SECTOR_SIZE;
  pInfo->EraseSectorsNumber = W25Q256JVEIQ_FLASH_SIZE / W25Q256JVEIQ_SECTOR_SIZE;
  pInfo->ProgPageSize = W25Q256JVEIQ_PAGE_SIZE;
  pInfo->ProgPagesNumber = W25Q256JVEIQ_FLASH_SIZE / W25Q256JVEIQ_PAGE_SIZE;

  return QSPI_OK;
}

/**
  * @brief  Reset the flash chip.
  * @retval QSPI status.
  */
uint8_t QSPI_ResetMemory(void)
{
  QSPI_CommandTypeDef s_command;
  HAL_StatusTypeDef hal_status;

  QSPI_DIAG(0x12000001U);
  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = RESET_ENABLE_CMD;

  hal_status = HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE);
  if (hal_status != HAL_OK)
  {
    QSPI_DIAG(0xE2010000U | ((uint32_t)hal_status << 16) | ((uint32_t)QSPIHandle.State << 8) | (QSPIHandle.ErrorCode & 0xFFU));
    QSPI_DIAG2(QSPIHandle.Instance->SR);
    return QSPI_ERROR;
  }

  QSPI_DIAG(0x12000002U);
  s_command.Instruction = RESET_MEMORY_CMD;
  hal_status = HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE);
  if (hal_status != HAL_OK)
  {
    QSPI_DIAG(0xE2020000U | ((uint32_t)hal_status << 16) | ((uint32_t)QSPIHandle.State << 8) | (QSPIHandle.ErrorCode & 0xFFU));
    QSPI_DIAG2(QSPIHandle.Instance->SR);
    return QSPI_ERROR;
  }

  QSPI_DIAG(0x12000003U);
  if (QSPI_AutoPollingMemReady(HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  QSPI_DIAG(0x12000004U);
  return QSPI_OK;
}

static uint8_t QSPI_EnableQuadMode(void)
{
  uint8_t status_reg2;

  if (QSPI_ReadStatusRegister(2U, &status_reg2) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if ((status_reg2 & W25Q256JVEIQ_SR2_QE) != 0U)
  {
    return QSPI_OK;
  }

  status_reg2 |= W25Q256JVEIQ_SR2_QE;
  if (QSPI_WriteStatusRegister(2U, status_reg2) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if (QSPI_ReadStatusRegister(2U, &status_reg2) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if ((status_reg2 & W25Q256JVEIQ_SR2_QE) == 0U)
  {
    return QSPI_ERROR;
  }

  return QSPI_OK;
}

/**
  * @brief  Send Write Enable and wait until WEL is set.
  * @retval QSPI status.
  */
static uint8_t QSPI_WriteEnable(void)
{
  QSPI_CommandTypeDef s_command;
  uint8_t status_reg1;
  uint32_t tickstart;

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = WRITE_ENABLE_CMD;

  if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  tickstart = HAL_GetTick();
  do
  {
    if (QSPI_ReadStatusRegister(1U, &status_reg1) != QSPI_OK)
    {
      return QSPI_ERROR;
    }

    if ((status_reg1 & W25Q256JVEIQ_SR1_WEL) != 0U)
    {
      return QSPI_OK;
    }
  } while ((HAL_GetTick() - tickstart) <= HAL_QPSI_TIMEOUT_DEFAULT_VALUE);

  return QSPI_ERROR;
}

/**
  * @brief  Wait until the flash BUSY bit is clear.
  * @param  Timeout: HAL timeout.
  * @retval QSPI status.
  */
static uint8_t QSPI_AutoPollingMemReady(uint32_t Timeout)
{
  uint8_t status_reg1;
  uint32_t tickstart = HAL_GetTick();

  do
  {
    if (QSPI_ReadStatusRegister(1U, &status_reg1) != QSPI_OK)
    {
      QSPI_DIAG(0xE3000000U | ((uint32_t)QSPIHandle.State << 8) | (QSPIHandle.ErrorCode & 0xFFU));
      QSPI_DIAG2(QSPIHandle.Instance->SR);
      return QSPI_ERROR;
    }

    if ((status_reg1 & W25Q256JVEIQ_SR1_BUSY) == 0U)
    {
      return QSPI_OK;
    }
  } while ((Timeout == HAL_MAX_DELAY) || ((HAL_GetTick() - tickstart) <= Timeout));

  QSPI_DIAG(0xE30000FFU);
  QSPI_DIAG2((uint32_t)status_reg1);
  return QSPI_ERROR;
}

static uint8_t QSPI_CheckWriteAccepted(void)
{
  uint8_t status_reg1;

  if (QSPI_ReadStatusRegister(1U, &status_reg1) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if ((status_reg1 & W25Q256JVEIQ_SR1_WEL) != 0U)
  {
    return QSPI_ERROR;
  }

  return QSPI_OK;
}

/**
  * @brief  Read the JEDEC ID.
  * @retval JEDEC ID as 0xEF4019, or 0 on error.
  */
uint32_t QSPI_FLASH_ReadID(void)
{
  QSPI_CommandTypeDef s_command;
  uint8_t pData[3];

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = READ_JEDEC_ID_CMD;
  s_command.DataMode = QSPI_DATA_1_LINE;
  s_command.NbData = 3;

  if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return 0U;
  }

  if (HAL_QSPI_Receive(&QSPIHandle, pData, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return 0U;
  }

  return ((uint32_t)pData[0] << 16) | ((uint32_t)pData[1] << 8) | (uint32_t)pData[2];
}

/**
  * @brief  Read the legacy manufacturer/device ID.
  * @retval Manufacturer/device ID, or 0 on error.
  */
uint32_t QSPI_FLASH_ReadDeviceID(void)
{
  QSPI_CommandTypeDef s_command;
  uint8_t pData[2];

  QSPI_CommandDefaults(&s_command);
  s_command.Instruction = READ_ID_CMD;
  s_command.AddressMode = QSPI_ADDRESS_1_LINE;
  s_command.AddressSize = QSPI_ADDRESS_24_BITS;
  s_command.Address = 0x000000U;
  s_command.DataMode = QSPI_DATA_1_LINE;
  s_command.NbData = 2;

  if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return 0U;
  }

  if (HAL_QSPI_Receive(&QSPIHandle, pData, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return 0U;
  }

  return ((uint32_t)pData[0] << 8) | (uint32_t)pData[1];
}

/**
  * @brief  Read one status register.
  * @param  reg: status register number, 1 to 3.
  * @param  value: destination byte.
  * @retval QSPI status.
  */
static uint8_t QSPI_ReadStatusRegister(uint8_t reg, uint8_t *value)
{
  QSPI_CommandTypeDef s_command;
  HAL_StatusTypeDef hal_status;

  QSPI_CommandDefaults(&s_command);

  if (reg == 1U)
  {
    s_command.Instruction = READ_STATUS_REG1_CMD;
  }
  else if (reg == 2U)
  {
    s_command.Instruction = READ_STATUS_REG2_CMD;
  }
  else if (reg == 3U)
  {
    s_command.Instruction = READ_STATUS_REG3_CMD;
  }
  else
  {
    return QSPI_ERROR;
  }

  s_command.DataMode = QSPI_DATA_1_LINE;
  s_command.NbData = 1;

  hal_status = HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE);
  if (hal_status != HAL_OK)
  {
    QSPI_DIAG(0xE3010000U | ((uint32_t)hal_status << 16) | ((uint32_t)QSPIHandle.State << 8) | (QSPIHandle.ErrorCode & 0xFFU));
    QSPI_DIAG2(QSPIHandle.Instance->SR);
    return QSPI_ERROR;
  }

  hal_status = HAL_QSPI_Receive(&QSPIHandle, value, HAL_QPSI_TIMEOUT_DEFAULT_VALUE);
  if (hal_status != HAL_OK)
  {
    QSPI_DIAG(0xE3020000U | ((uint32_t)hal_status << 16) | ((uint32_t)QSPIHandle.State << 8) | (QSPIHandle.ErrorCode & 0xFFU));
    QSPI_DIAG2(QSPIHandle.Instance->SR);
    return QSPI_ERROR;
  }

  return QSPI_OK;
}

/**
  * @brief  Write one status register.
  * @param  reg: status register number, 1 to 3.
  * @param  value: byte to write.
  * @retval QSPI status.
  */
static uint8_t QSPI_WriteStatusRegister(uint8_t reg, uint8_t value)
{
  QSPI_CommandTypeDef s_command;

  if (QSPI_WriteEnable() != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  QSPI_CommandDefaults(&s_command);

  if (reg == 1U)
  {
    s_command.Instruction = WRITE_STATUS_REG1_CMD;
  }
  else if (reg == 2U)
  {
    s_command.Instruction = WRITE_STATUS_REG2_CMD;
  }
  else if (reg == 3U)
  {
    s_command.Instruction = WRITE_STATUS_REG3_CMD;
  }
  else
  {
    return QSPI_ERROR;
  }

  s_command.DataMode = QSPI_DATA_1_LINE;
  s_command.NbData = 1;

  if (HAL_QSPI_Command(&QSPIHandle, &s_command, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  if (HAL_QSPI_Transmit(&QSPIHandle, &value, HAL_QPSI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    return QSPI_ERROR;
  }

  if (QSPI_AutoPollingMemReady(W25Q256JVEIQ_SECTOR_ERASE_MAX_TIME) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  if (QSPI_CheckWriteAccepted() != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  return QSPI_OK;
}

/**
  * @brief  Read one status register.
  * @retval Register value, or QSPI_ERROR on failure.
  */
uint32_t QSPI_FLASH_ReadStatusReg(uint8_t reg)
{
  uint8_t value;

  if (QSPI_ReadStatusRegister(reg, &value) != QSPI_OK)
  {
    return QSPI_ERROR;
  }

  return value;
}

/**
  * @brief  Write one status register.
  * @retval QSPI status.
  */
uint32_t QSPI_FLASH_WriteStatusReg(uint8_t reg, uint8_t regvalue)
{
  return QSPI_WriteStatusRegister(reg, regvalue);
}

void QSPI_Set_WP_High(void)
{
  /* WP is controlled by the CubeMX QSPI IO2 pin configuration. */
}

void QSPI_Set_WP_TO_QSPI_IO(void)
{
  /* CubeMX owns the QSPI IO2 pin configuration. */
}

void QSPI_FLASH_Wait_Busy(void)
{
  while (BSP_QSPI_GetStatus() == QSPI_BUSY)
  {
  }
}

/***************************** End of file ************************************/
