# STM32H7 W25Q256JVEIQ QSPI Flash API

This document describes the QSPI flash driver in `bsp_qspi_flash.c/.h`.

## Target Device

- MCU: STM32H7 with STM32 HAL QSPI driver.
- Flash: Winbond W25Q256JVEIQ.
- Capacity: 256 Mbit / 32 MByte.
- JEDEC ID: `0xEF4019`.
- Page size: 256 bytes.
- Smallest erase unit: 4 KB sector.
- The driver enters 4-byte address mode during initialization.

## Initialization

```c
void QSPI_FLASH_Init(void);
uint8_t BSP_QSPI_Init(void);
```

Call the CubeMX generated `MX_QUADSPI_Init()` first, then call `QSPI_FLASH_Init()`.
`QSPI_FLASH_Init()` initializes the flash chip by resetting it, enabling Quad mode,
and entering 4-byte address mode.

Return values:

- `QSPI_OK`: success.
- `QSPI_ERROR`: failure.

Example:

```c
MX_QUADSPI_Init();
QSPI_FLASH_Init();
```

## Read Flash ID

```c
uint32_t QSPI_FLASH_ReadID(void);
uint32_t QSPI_FLASH_ReadDeviceID(void);
```

`QSPI_FLASH_ReadID()` returns the JEDEC ID. A W25Q256JVEIQ should return
`0xEF4019`. The function returns `0` if the read fails.

## Read Data

```c
uint8_t BSP_QSPI_Read(uint8_t *pData, uint32_t ReadAddr, uint32_t Size);
uint8_t BSP_QSPI_FastRead(uint8_t *pData, uint32_t ReadAddr, uint32_t Size);
```

`BSP_QSPI_Read()` uses standard SPI Read `0x03` after the flash has entered
4-byte address mode. The command, address, and data phases use one line. This is
the conservative read path used by the basic read/write test.

`BSP_QSPI_FastRead()` uses standard Quad I/O Fast Read `0xEB` after the flash has
entered 4-byte address mode.

Parameters:

- `pData`: destination buffer.
- `ReadAddr`: flash offset, from `0x00000000` to `0x01FFFFFF`.
- `Size`: number of bytes to read.

## Write Data

```c
uint8_t BSP_QSPI_Write(uint8_t *pData, uint32_t WriteAddr, uint32_t Size);
```

The driver uses standard Page Program `0x02` after the flash has entered 4-byte
address mode. The command, address, and data phases use one line. This is the
conservative write path used by the basic read/write test.

Do not enable four-line programming by changing only `DataMode` while keeping
Page Program `0x02`. Command `0x02` is a 1-1-1 command and must receive data on
one line. For four-line data programming, use `0x32` and confirm the IO2/IO3
quad data pins are reliable first.

The driver does not use dedicated 4-byte program commands such as `0x12` or
`0x34`, because these commands were observed to be ignored on the tested board.

Notes:

- Flash bits can only change from `1` to `0` during programming.
- Erase the target sector before writing new data.
- The function automatically splits writes at 256-byte page boundaries.
- The function does not erase data automatically.

## Erase Data

```c
uint8_t BSP_QSPI_Erase_Block(uint32_t BlockAddress);
uint8_t BSP_QSPI_Erase_Chip(void);
```

`BSP_QSPI_Erase_Block()` erases one 4 KB sector. It uses standard Sector Erase
`0x20` after the flash has entered 4-byte address mode. It does not use
dedicated 4-byte Sector Erase `0x21`, because that command was observed to leave
WEL set and did not start the erase operation on the tested board.

`BlockAddress` can point anywhere inside the target sector, but using a 4 KB
aligned address is recommended.

`BSP_QSPI_Erase_Chip()` erases the whole 32 MB flash. This operation takes a long
time and destroys all flash data.

## Status and Geometry

```c
uint8_t BSP_QSPI_GetStatus(void);
uint8_t BSP_QSPI_GetInfo(QSPI_Info *pInfo);
uint32_t QSPI_FLASH_ReadStatusReg(uint8_t reg);
uint32_t QSPI_FLASH_WriteStatusReg(uint8_t reg, uint8_t regvalue);
```

`BSP_QSPI_GetStatus()` returns `QSPI_BUSY` while the flash BUSY bit is set.
`BSP_QSPI_GetInfo()` returns flash size, sector size, page size, and counts.
`QSPI_FLASH_ReadStatusReg()` and `QSPI_FLASH_WriteStatusReg()` access status
registers 1 to 3.

## Memory-Mapped Mode

```c
uint32_t QSPI_EnableMemoryMappedMode(void);
```

This enables STM32 QSPI memory-mapped mode. The usual STM32H7 QSPI base address
is `0x90000000`, but the final address depends on the project memory map.

Important notes:

- Call `HAL_QSPI_Abort(&QSPIHandle)` before returning to command mode.
- Prefer enabling memory-mapped mode only after erase/write/verify is complete.
- If D-Cache is enabled and the QSPI memory region is cacheable, invalidate the
  mapped address range after command-mode erase or program operations.
- A simpler option is to configure the QSPI memory-mapped MPU region as
  non-cacheable for data tests.

## D-Cache and DMA Notes

The current driver uses blocking `HAL_QSPI_Transmit()` and `HAL_QSPI_Receive()`,
not `HAL_QSPI_Transmit_DMA()` or `HAL_QSPI_Receive_DMA()`. Therefore the normal
read/write APIs do not require D-Cache clean/invalidate operations for their
source or destination buffers.

If the driver is changed to DMA later:

- Clean the D-Cache for TX buffers before starting DMA.
- Invalidate the D-Cache for RX buffers after DMA completes.
- Align the cache maintenance range to 32-byte cache line boundaries.
- Do not use DTCM buffers for DMA transfers on STM32H7.

## Basic Example

```c
uint8_t tx[256];
uint8_t rx[256];
uint32_t addr = W25Q256JVEIQ_FLASH_SIZE - W25Q256JVEIQ_SECTOR_SIZE;

MX_QUADSPI_Init();
QSPI_FLASH_Init();

if (QSPI_FLASH_ReadID() != sFLASH_ID) {
  Error_Handler();
}

memset(tx, 0x5A, sizeof(tx));
BSP_QSPI_Erase_Block(addr);
BSP_QSPI_Write(tx, addr, sizeof(tx));
BSP_QSPI_Read(rx, addr, sizeof(rx));
```

## Test Code

The folder also provides a small test module:

- `qspi_flash_test.h`
- `qspi_flash_test.c`

The test erases the last 4 KB sector by default:

```c
W25Q256JVEIQ_FLASH_SIZE - W25Q256JVEIQ_SECTOR_SIZE
```

Override `QSPI_FLASH_TEST_ADDR` if that sector contains useful data.

Enable Quad I/O fast-read verification with:

```c
#define QSPI_FLASH_TEST_ENABLE_FAST_READ 1U
```

Enable memory-mapped read verification with:

```c
#define QSPI_FLASH_TEST_ENABLE_MMAP 1U
```

The memory-mapped test invalidates the tested D-Cache range before comparing
data, so it is suitable for projects with D-Cache enabled.
