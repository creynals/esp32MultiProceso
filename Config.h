#pragma once

// ============================
// Configuración General
// ============================
#define DEVICE_NAME              "SprinterONE"
#define DEFAULT_SAMPLE_HZ        100
#define DEFAULT_WHEEL_DIAMETER_MM 700

// ============================
// SD Card Configuration
// ============================
#define SD_USE_SPI               1    // 1 para SPI, 0 para SD_MMC

#if SD_USE_SPI
  // Pines para conexión SPI
  #define SD_SPI_MOSI            23
  #define SD_SPI_MISO            19
  #define SD_SPI_SCK             18
  #define SD_SPI_CS              5
#else
  // Para SD_MMC
  #define SD_MOUNT_POINT         "/sdcard"
  #define SDMMC_ONE_BIT          true
#endif

#define RUN_DIR                  "/RUNS"

// ============================
// BLE Configuration
// ============================
#define BLE_MTU_SIZE             185
#define BLE_CHUNK_SIZE           180   // Tamaño seguro para chunks de datos
