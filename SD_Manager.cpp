#include <Arduino.h>
#include <FS.h>
#include "SD_Manager.h"

namespace {
  bool    sd_ok = false;
  fs::FS* fsPtr = nullptr;
  File    current;
  String  currentName;

  String makeRunName(const String& dt){
    if (dt.length() >= 14) return "SPRINT_" + dt + ".csv";
    return "SPRINT_" + String(millis()) + ".csv";
  }

  void printCardInfo(){
#if SD_USE_SPI
    uint8_t cardType = SD.cardType(); Serial.print("Card type: ");
    if(cardType==CARD_MMC) Serial.println("MMC");
    else if(cardType==CARD_SD) Serial.println("SDSC");
    else if(cardType==CARD_SDHC) Serial.println("SDHC/SDXC");
    else Serial.println("UNKNOWN");
    uint64_t cardSize=SD.cardSize();
    if(cardSize>0) Serial.printf("Card size: %.2f GB\n",(double)cardSize/(1024.0*1024.0*1024.0));
#else
    uint64_t cardSize=SD_MMC.cardSize();
    if(cardSize>0) Serial.printf("SDMMC size: %.2f GB\n",(double)cardSize/(1024.0*1024.0*1024.0));
#endif
  }
}

namespace SDM {

bool begin(){
#if SD_USE_SPI
  Serial.println("[SD] Using SPI backend");
  SPI.begin(SD_SPI_SCK, SD_SPI_MISO, SD_SPI_MOSI, SD_SPI_CS);

  const uint32_t freqs[]={20000000UL,10000000UL,4000000UL};
  for(int i=0;i<3;i++){
    uint32_t f=freqs[i];
    bool ok=SD.begin(SD_SPI_CS, SPI, f);
    if(ok){
      sd_ok=true; fsPtr=&SD;
      Serial.printf("[SD] Mounted over SPI @ %lu Hz (CS=%d, MOSI=%d, MISO=%d, SCK=%d)\n",
                    (unsigned long)f, SD_SPI_CS, SD_SPI_MOSI, SD_SPI_MISO, SD_SPI_SCK);
      break;
    } else {
      Serial.printf("[SD] mount FAILED @ %lu Hz. Retrying...\n",(unsigned long)f);
      delay(300);
    }
  }
  if(!sd_ok){ Serial.println("[SD] Not mounted over SPI."); return false; }
#else
  Serial.println("[SD] Using SD_MMC backend");
  const uint32_t freqs[]={20000000UL,10000000UL,4000000UL};
  for(int a=0;a<3;a++){
    uint32_t f=freqs[a];
    bool ok=SD_MMC.begin(SD_MOUNT_POINT, SDMMC_ONE_BIT, false, f);
    if(ok){
      sd_ok=true; fsPtr=&SD_MMC;
      Serial.printf("[SD] SD_MMC mounted @ %lu Hz (1-bit=%s)\n",(unsigned long)f, SDMMC_ONE_BIT?"YES":"NO");
      break;
    } else {
      Serial.printf("[SD] SD_MMC mount FAILED @ %lu Hz. Retrying...\n",(unsigned long)f);
      delay(300);
    }
  }
  if(!sd_ok){ Serial.println("[SD] SD_MMC not mounted."); return false; }
#endif

  if(!ensureRunDir()){
    Serial.print("[SD] Failed to ensure ");
    Serial.println(RUN_DIR);
    return false;
  }
  printCardInfo();
  return true;
}

bool hasSD(){ return sd_ok; }

bool ensureRunDir(){
  if(!sd_ok||!fsPtr) return false;
  if(!fsPtr->exists(RUN_DIR)) return fsPtr->mkdir(RUN_DIR);
  return true;
}

bool startRunFile(const String& dt){
  if(!sd_ok||!fsPtr) return false;
  if(current){ current.flush(); current.close(); }
  String name=makeRunName(dt);
  String path=String(RUN_DIR)+"/"+name;
  current = fsPtr->open(path, FILE_WRITE);
  if(!current){
    Serial.println("[SD] open(FILE_WRITE) failed");
    return false;
  }
  currentName=name;
  current.println("TIME_MS,CADENCIA_RPM,ODO_M,VEL_KMH,GX_DPS,GY_DPS,GZ_DPS,AX_G,AY_G,AZ_G");
  current.flush();
  return true;
}

bool writeCSVLine(uint32_t t_ms,float rpm,float odo_m,float vel_kmh,
                  float gx,float gy,float gz,float ax,float ay,float az){
  if(!current) return false;

  String line; line.reserve(96);
  line += String(t_ms);      line += ',';
  line += String(rpm,2);     line += ',';
  line += String(odo_m,2);   line += ',';
  line += String(vel_kmh,2); line += ',';
  line += String(gx,2);      line += ',';
  line += String(gy,2);      line += ',';
  line += String(gz,2);      line += ',';
  line += String(ax,3);      line += ',';
  line += String(ay,3);      line += ',';
  line += String(az,3);

  current.println(line);

  static uint32_t lastFlush=0;
  if (current.size()%4096 < 32) current.flush();
  uint32_t now = millis();
  if (now - lastFlush > 700) { current.flush(); lastFlush = now; }

  return true;
}

void closeFile(){
  if(current){ current.flush(); current.close(); }
  currentName="";
}

void listFiles(ListCallback cb){
  if(!sd_ok||!fsPtr) return;
  File dir=fsPtr->open(RUN_DIR);
  if(!dir||!dir.isDirectory()){ if(dir) dir.close(); return; }
  for(;;){
    File f=dir.openNextFile();
    if(!f) break;
    if(!f.isDirectory()){
      String full=String(f.name());
      String disp=full;
      int idx=full.lastIndexOf('/');
      if(idx>=0 && idx+1<(int)full.length()) disp=full.substring(idx+1);
      cb(disp, f.size());
    }
    f.close();
  }
  dir.close();
}

bool deleteFile(const String& name){
  if(!sd_ok||!fsPtr) return false;
  String path=String(RUN_DIR)+"/"+name;
  return fsPtr->remove(path);
}

File openForRead(const String& name){
  if(!sd_ok||!fsPtr) return File();
  String path=String(RUN_DIR)+"/"+name;
  return fsPtr->open(path, FILE_READ);
}

bool fileExists(const String& name){
  if(!sd_ok||!fsPtr) return false;
  String path=String(RUN_DIR)+"/"+name;
  return fsPtr->exists(path);
}

size_t getFileSize(const String& name){
  if(!sd_ok||!fsPtr) return 0;
  String path=String(RUN_DIR)+"/"+name;
  File f = fsPtr->open(path, FILE_READ);
  if(!f) return 0;
  size_t sz = f.size();
  f.close();
  return sz;
}

} // namespace SDM
