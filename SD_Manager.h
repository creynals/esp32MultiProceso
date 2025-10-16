#pragma once
#include <Arduino.h>
#include "Config.h"
#include <FS.h>

#if SD_USE_SPI
  #include <SD.h>
  #include <SPI.h>
#else
  #include <SD_MMC.h>
#endif

namespace SDM {
  using ListCallback = void (*)(const String&, unsigned int);

  bool begin();
  bool hasSD();
  bool ensureRunDir();

  bool startRunFile(const String& dateTimeStr);
  bool writeCSVLine(uint32_t t_ms, float rpm, float odo_m, float vel_kmh,
                    float gx, float gy, float gz, float ax, float ay, float az);
  void closeFile();

  void listFiles(ListCallback cb);
  bool deleteFile(const String& name);
  File openForRead(const String& name);
  bool fileExists(const String& name);
  size_t getFileSize(const String& name);
}
