#include "quadspi.h"
#include "main.h"
#include "gpio.h"
#include <string.h>

#include "bsp_qspi_flash.h"

#define LOADER_OK	0x1
#define LOADER_FAIL	0x0

#define LOADER_FLASH_BASE      QSPI_MMAP_BASE_ADDR
#define LOADER_FLASH_SIZE      W25Q256JVEIQ_FLASH_SIZE
#define LOADER_SECTOR_SIZE     W25Q256JVEIQ_SECTOR_SIZE
#define LOADER_DIAG(value)     ((void)0)

//extern void SystemClock_Config(void);
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MPU_Config(void);
static void Loader_ClearZI(void);
static uint32_t Loader_GetFlashOffset(uint32_t Address);
static uint32_t Loader_GetMemoryAddress(uint32_t Address);
static int Loader_CheckRange(uint32_t Offset, uint32_t Size);

extern uint32_t Image$$PrgData$$ZI$$Base;
extern uint32_t Image$$PrgData$$ZI$$Limit;

HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
	(void)TickPriority;

	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0U;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

	return HAL_OK;
}

uint32_t HAL_GetTick(void)
{
	uint32_t cycles_per_ms = SystemCoreClock / 1000U;

	if (cycles_per_ms == 0U)
	{
		cycles_per_ms = 1U;
	}

	return DWT->CYCCNT / cycles_per_ms;
}

void HAL_Delay(uint32_t Delay)
{
	uint32_t tickstart = HAL_GetTick();

	while ((HAL_GetTick() - tickstart) < Delay)
	{
	}
}

static uint32_t Loader_GetFlashOffset(uint32_t Address)
{
	if (Address >= LOADER_FLASH_BASE)
	{
		return Address - LOADER_FLASH_BASE;
	}

	return Address;
}

static uint32_t Loader_GetMemoryAddress(uint32_t Address)
{
	if (Address < LOADER_FLASH_BASE)
	{
		return Address + LOADER_FLASH_BASE;
	}

	return Address;
}

static int Loader_CheckRange(uint32_t Offset, uint32_t Size)
{
	if (Offset >= LOADER_FLASH_SIZE)
	{
		return 0;
	}

	if (Size > (LOADER_FLASH_SIZE - Offset))
	{
		return 0;
	}

	return 1;
}

static void Loader_ClearZI(void)
{
	uint8_t *zi_base = (uint8_t *)&Image$$PrgData$$ZI$$Base;
	uint8_t *zi_limit = (uint8_t *)&Image$$PrgData$$ZI$$Limit;

	if (zi_limit > zi_base)
	{
		memset(zi_base, 0, (size_t)(zi_limit - zi_base));
	}
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 5;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }

  HAL_RCC_EnableCSS();
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_QSPI;
  PeriphClkInitStruct.PLL2.PLL2M = 25;
  PeriphClkInitStruct.PLL2.PLL2N = 200;
  PeriphClkInitStruct.PLL2.PLL2P = 2;
  PeriphClkInitStruct.PLL2.PLL2Q = 1;
  PeriphClkInitStruct.PLL2.PLL2R = 1;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_0;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOMEDIUM;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 0;
  PeriphClkInitStruct.QspiClockSelection = RCC_QSPICLKSOURCE_PLL2;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

 /* MPU Configuration */
void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER1;
  MPU_InitStruct.BaseAddress = 0x90000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_32MB;
  MPU_InitStruct.SubRegionDisable = 0x0;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
 * @brief  System initialization.
 * @param  None
 * @retval  LOADER_OK = 1	: Operation succeeded
 * @retval  LOADER_FAIL = 0	: Operation failed
 */
int Init(void) {

	Loader_ClearZI();
	LOADER_DIAG(0x10000001U);
	*(uint32_t*)0xE000EDF0=0xA05F0000; //enable interrupts in debug
	__set_PRIMASK(1); //keep interrupts disabled; this loader has no vector table

	SystemInit();
	LOADER_DIAG(0x10000002U);

/* ADAPTATION TO THE DEVICE
 *
 * change VTOR setting for H7 device
 * SCB->VTOR = 0x24000000 | 0x200;
 *
 * change VTOR setting for other devices
 * SCB->VTOR = 0x20000000 | 0x200;
 *
 * */
	/* MPU Configuration--------------------------------------------------------*/
  MPU_Config();
	LOADER_DIAG(0x10000003U);
	
	HAL_Init();
	LOADER_DIAG(0x10000004U);

    SystemClock_Config();
	LOADER_DIAG(0x10000005U);

    PeriphCommonClock_Config();
	LOADER_DIAG(0x10000015U);

    MX_GPIO_Init();
	LOADER_DIAG(0x10000006U);
	
	__HAL_RCC_QSPI_FORCE_RESET();  //completely reset peripheral
    __HAL_RCC_QSPI_RELEASE_RESET();
	
	MX_QUADSPI_Init();
	LOADER_DIAG(0x10000007U);

//	if (CSP_QUADSPI_Init() != HAL_OK)
	if (BSP_QSPI_Init() == QSPI_ERROR)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}
	LOADER_DIAG(0x10000008U);

	if (QSPI_EnableMemoryMappedMode() == QSPI_ERROR)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}
	LOADER_DIAG(0x10000009U);

	__set_PRIMASK(0); //restore debugger-friendly state
	return LOADER_OK;
}

/**
 * @brief   Program memory.
 * @param   Address: page address
 * @param   Size   : size of data
 * @param   buffer : pointer to data buffer
 * @retval  LOADER_OK = 1		: Operation succeeded
 * @retval  LOADER_FAIL = 0	: Operation failed
 */
int Write(uint32_t Address, uint32_t Size, uint8_t* buffer) {
	uint32_t flash_offset = Loader_GetFlashOffset(Address);

	__set_PRIMASK(1); //keep interrupts disabled; HAL timeouts use DWT

	if(HAL_QSPI_Abort(&hqspi) != HAL_OK)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}

	if (Loader_CheckRange(flash_offset, Size) == 0)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}

//	if (CSP_QSPI_WriteMemory((uint8_t*) buffer, (Address & (0x0fffffff)),Size) != HAL_OK)
	if (BSP_QSPI_QuadWrite(buffer, flash_offset, Size) == QSPI_ERROR)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}

	if (QSPI_EnableMemoryMappedMode() == QSPI_ERROR)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}

	__set_PRIMASK(0); //restore debugger-friendly state
	return LOADER_OK;
}

/**
 * @brief   Sector erase.
 * @param   EraseStartAddress :  erase start address
 * @param   EraseEndAddress   :  erase end address
 * @retval  LOADER_OK = 1		: Operation succeeded
 * @retval  LOADER_FAIL = 0	: Operation failed
 */
int SectorErase(uint32_t EraseStartAddress, uint32_t EraseEndAddress) {
	uint32_t erase_start = Loader_GetFlashOffset(EraseStartAddress);
	uint32_t erase_end = Loader_GetFlashOffset(EraseEndAddress);

	__set_PRIMASK(1); //keep interrupts disabled; HAL timeouts use DWT

	if(HAL_QSPI_Abort(&hqspi) != HAL_OK)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}


//	if (CSP_QSPI_EraseSector(EraseStartAddress, EraseEndAddress) != HAL_OK)
//	{
//		__set_PRIMASK(1); //disable interrupts
//		return LOADER_FAIL;
//	}
	erase_start &= ~(LOADER_SECTOR_SIZE - 1U);
	erase_end = (erase_end + LOADER_SECTOR_SIZE - 1U) & ~(LOADER_SECTOR_SIZE - 1U);

	if (erase_end <= erase_start)
	{
		erase_end = erase_start + LOADER_SECTOR_SIZE;
	}

	if (erase_start >= LOADER_FLASH_SIZE)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}

	if (erase_end > LOADER_FLASH_SIZE)
	{
		erase_end = LOADER_FLASH_SIZE;
	}

	for (uint32_t i = erase_start; i < erase_end; i += LOADER_SECTOR_SIZE) {
		if (BSP_QSPI_Erase_Block(i) == QSPI_ERROR)
		{
			__set_PRIMASK(0); //restore debugger-friendly state
			return LOADER_FAIL;
		}
	}

	if (QSPI_EnableMemoryMappedMode() == QSPI_ERROR)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}

	__set_PRIMASK(0); //restore debugger-friendly state
	return LOADER_OK;
}

/**
 * Description :
 * Mass erase of external flash area
 * Optional command - delete in case usage of mass erase is not planed
 * Inputs    :
 *      none
 * outputs   :
 *     none
 * Note: Optional for all types of device
 */
int MassErase(uint32_t Parallelism) {

	__set_PRIMASK(1); //keep interrupts disabled; HAL timeouts use DWT
	(void)Parallelism;

	if(HAL_QSPI_Abort(&hqspi) != HAL_OK)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}


//	if (CSP_QSPI_Erase_Chip() != HAL_OK)
	if (BSP_QSPI_Erase_Chip() == QSPI_ERROR)
	{
		 __set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}

	if (QSPI_EnableMemoryMappedMode() == QSPI_ERROR)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}

	__set_PRIMASK(0); //restore debugger-friendly state
	return LOADER_OK;
}

/**
 * Description :
 * Calculates checksum value of the memory zone
 * Inputs    :
 *      StartAddress  : Flash start address
 *      Size          : Size (in WORD)
 *      InitVal       : Initial CRC value
 * outputs   :
 *     R0             : Checksum value
 * Note: Optional for all types of device
 */
uint32_t CheckSum(uint32_t StartAddress, uint32_t Size, uint32_t InitVal) {
	uint8_t missalignementAddress = StartAddress % 4;
	uint8_t missalignementSize = Size;
	int cnt;
	uint32_t Val;

	StartAddress -= StartAddress % 4;
	Size += (Size % 4 == 0) ? 0 : 4 - (Size % 4);

	for (cnt = 0; cnt < Size; cnt += 4) {
		Val = *(uint32_t*) StartAddress;
		if (missalignementAddress) {
			switch (missalignementAddress) {
			case 1:
				InitVal += (uint8_t) (Val >> 8 & 0xff);
				InitVal += (uint8_t) (Val >> 16 & 0xff);
				InitVal += (uint8_t) (Val >> 24 & 0xff);
				missalignementAddress -= 1;
				break;
			case 2:
				InitVal += (uint8_t) (Val >> 16 & 0xff);
				InitVal += (uint8_t) (Val >> 24 & 0xff);
				missalignementAddress -= 2;
				break;
			case 3:
				InitVal += (uint8_t) (Val >> 24 & 0xff);
				missalignementAddress -= 3;
				break;
			}
		} else if ((Size - missalignementSize) % 4 && (Size - cnt) <= 4) {
			switch (Size - missalignementSize) {
			case 1:
				InitVal += (uint8_t) Val;
				InitVal += (uint8_t) (Val >> 8 & 0xff);
				InitVal += (uint8_t) (Val >> 16 & 0xff);
				missalignementSize -= 1;
				break;
			case 2:
				InitVal += (uint8_t) Val;
				InitVal += (uint8_t) (Val >> 8 & 0xff);
				missalignementSize -= 2;
				break;
			case 3:
				InitVal += (uint8_t) Val;
				missalignementSize -= 3;
				break;
			}
		} else {
			InitVal += (uint8_t) Val;
			InitVal += (uint8_t) (Val >> 8 & 0xff);
			InitVal += (uint8_t) (Val >> 16 & 0xff);
			InitVal += (uint8_t) (Val >> 24 & 0xff);
		}
		StartAddress += 4;
	}

	return (InitVal);
}

/**
 * Description :
 * Verify flash memory with RAM buffer and calculates checksum value of
 * the programmed memory
 * Inputs    :
 *      FlashAddr     : Flash address
 *      RAMBufferAddr : RAM buffer address
 *      Size          : Size (in WORD)
 *      InitVal       : Initial CRC value
 * outputs   :
 *     R0             : Operation failed (address of failure)
 *     R1             : Checksum value
 * Note: Optional for all types of device
 */
uint64_t Verify(uint32_t MemoryAddr, uint32_t RAMBufferAddr, uint32_t Size, uint32_t missalignement){

	__set_PRIMASK(1); //keep interrupts disabled; HAL timeouts use DWT
	uint32_t VerifiedData = 0, InitVal = 0;
	uint32_t memory_addr = Loader_GetMemoryAddress(MemoryAddr);
	uint64_t checksum;
	Size *= 4;

//	if (CSP_QSPI_EnableMemoryMappedMode() != HAL_OK)
	if(HAL_QSPI_Abort(&hqspi) != HAL_OK)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}

	if (QSPI_EnableMemoryMappedMode() == QSPI_ERROR)
	{
		__set_PRIMASK(0); //restore debugger-friendly state
		return LOADER_FAIL;
	}

	QSPI_InvalidateDCacheRange(memory_addr, Size);

	checksum = CheckSum(memory_addr + (missalignement & 0xf),
			Size - ((missalignement >> 16) & 0xF), InitVal);
	while (Size > VerifiedData) {
		if (*((uint8_t*) memory_addr + VerifiedData)
				!= *((uint8_t*) RAMBufferAddr + VerifiedData)){
			__set_PRIMASK(0); //restore debugger-friendly state
			return ((checksum << 32) + (memory_addr + VerifiedData));
		}
		VerifiedData++;
	}

	__set_PRIMASK(0); //restore debugger-friendly state
	return (checksum << 32);
}

void Error_Handler(void) {
}
