#include <Arduino.h>
#include "Config.h"
#include "BLE_Handler.h"
//#include "Sensor_Manager.h"
#include "SD_Manager.h"
//#include "Menu_System.h"
//#include "Sprint_Controller.h"

void setup(){
  Serial.begin(115200);
  delay(200);
  
  Serial.println("\n=================================");
  Serial.println("SprinterONE v1.1 - Echo Mode");
  Serial.println("=================================\n");

  BLEH::begin();
  //Sensors::begin();
  SDM::begin();
  //MenuSys::begin();
  //SprintCtl::begin();

  //MenuSys::setSampleHz(DEFAULT_SAMPLE_HZ);
  //MenuSys::setWheelMM(DEFAULT_WHEEL_DIAMETER_MM);

  //LED_OFF();

  Serial.println("[MAIN] Setup completado");
  Serial.println("[MAIN] Esperando comandos via BLE...\n");
}

void loop(){
  BLEH::loop();
  //MenuSys::loop();
  //SprintCtl::loop();

  // Verificar si hay una línea completa recibida por BLE
  if (BLEH::availableLine()) {
    String cmd = BLEH::readLine();
    
    // Imprimir en Serial Monitor
    Serial.println("┌─────────────────────────────────");
    Serial.print("│ Comando recibido: ");
    Serial.println(cmd);
    Serial.println("└─────────────────────────────────");
    
    // Procesar el comando
    handleCommand(cmd);
  }

  delay(2);
}

// Función para procesar comandos recibidos
void handleCommand(const String& cmd) {
  String response = "";
  
  // Eliminar espacios al inicio y final
  String cleanCmd = cmd;
  cleanCmd.trim();
  
  // Echo simple: responder con el mismo mensaje
  if (cleanCmd.startsWith("ECHO:")) {
    String message = cleanCmd.substring(5);
    response = "ECHO_REPLY:" + message;
    Serial.println("[MAIN] Enviando echo reply: " + response);
  }
  // Comando PING para test de conexión
  else if (cleanCmd == "PING") {
    response = "PONG";
    Serial.println("[MAIN] PING recibido, respondiendo PONG");
  }
  // Comando para obtener información del dispositivo
  else if (cleanCmd == "INFO") {
    response = "DEVICE:SprinterONE,VERSION:1.1,STATUS:OK";
    Serial.println("[MAIN] INFO solicitado");
  }
  // Comando para obtener versión
  else if (cleanCmd == "VERSION") {
    response = "Firmware VERSION:1.1,Lenguaje:Spanish";
    Serial.println("[MAIN] VERSION solicitado");
  }
  // Comando para obtener estado
  else if (cleanCmd == "STATUS") {
    response = "STATUS:OK";
    Serial.println("[MAIN] STATUS solicitado");
  }
  // Comando para listar archivos en SD
  else if (cleanCmd == "READ_SD") {
    Serial.println("[MAIN] READ_SD solicitado");
    handleReadSD();
    return; // No enviar respuesta aquí, handleReadSD lo hace
  }
  // Comando para transferir un archivo específico
  else if (cleanCmd.startsWith("TRANSFER_FILE:")) {
    String filename = cleanCmd.substring(14); // Extraer nombre después de "TRANSFER_FILE:"
    filename.trim();
    Serial.println("[MAIN] TRANSFER_FILE solicitado: " + filename);
    handleTransferFile(filename);
    return; // No enviar respuesta aquí, handleTransferFile lo hace
  }
  // Comando desconocido
  else {
    response = "UNKNOWN_COMMAND:" + cleanCmd;
    Serial.println("[MAIN] Comando desconocido: " + cleanCmd);
  }
 
  // Enviar respuesta de vuelta al cliente
  BLEH::sendLine(response);
  
  Serial.println("[MAIN] Respuesta enviada\n");
}

void handleReadSD() {
  // Verificar si SD está disponible
  if (!SDM::hasSD()) {
    Serial.println("[MAIN] Error: SD no montada");
    BLEH::sendLine("ERROR:SD_NOT_MOUNTED");
    return;
  }
  
  Serial.println("[MAIN] Listando archivos...");
  
  // Callback para procesar cada archivo
  auto listCallback = [](const String& name, unsigned int size) {
    // Solo procesar archivos .csv
    if (name.endsWith(".csv")) {
      String fileLine = "FILE:" + name + "," + String(size);
      BLEH::sendLine(fileLine);
      Serial.println("[MAIN] -> " + fileLine);
      delay(5);
    }
  };
  
  // Listar archivos usando SDM
  SDM::listFiles(listCallback);
  
  // Enviar marca de fin de lista
  BLEH::sendLine("END_FILE_LIST");
  Serial.println("[MAIN] Lista de archivos enviada\n");
}

void handleTransferFile(const String& filename) {
  // Verificar si SD está disponible
  if (!SDM::hasSD()) {
    Serial.println("[MAIN] Error: SD no montada");
    BLEH::sendLine("ERROR:SD_NOT_MOUNTED");
    return;
  }

  // Verificar que el archivo existe
  if (!SDM::fileExists(filename)) {
    Serial.println("[MAIN] Error: Archivo no encontrado: " + filename);
    BLEH::sendLine("ERROR:FILE_NOT_FOUND");
    return;
  }

  // Obtener tamaño del archivo
  size_t fileSize = SDM::getFileSize(filename);
  if (fileSize == 0) {
    Serial.println("[MAIN] Error: Archivo vacío o no se pudo leer");
    BLEH::sendLine("ERROR:FILE_EMPTY");
    return;
  }

  // Abrir archivo para lectura
  File file = SDM::openForRead(filename);
  if (!file) {
    Serial.println("[MAIN] Error: No se pudo abrir el archivo");
    BLEH::sendLine("ERROR:CANNOT_OPEN_FILE");
    return;
  }

  Serial.println("[MAIN] Iniciando transferencia de archivo: " + filename);
  Serial.printf("[MAIN] Tamaño del archivo: %u bytes\n", fileSize);

  // Enviar encabezado de inicio de transferencia
  String header = "FILE_START:" + filename + "," + String(fileSize);
  BLEH::sendLine(header);
  delay(10);

  // Buffer para leer chunks del archivo
  const size_t CHUNK_SIZE = BLE_CHUNK_SIZE;
  uint8_t buffer[CHUNK_SIZE];
  size_t totalSent = 0;
  size_t chunkNumber = 0;

  // Leer y enviar archivo en chunks
  while (file.available()) {
    // Verificar si aún estamos conectados
    if (!BLEH::isConnected()) {
      Serial.println("[MAIN] Error: Conexión BLE perdida durante transferencia");
      file.close();
      return;
    }

    // Leer chunk del archivo
    size_t bytesRead = file.read(buffer, CHUNK_SIZE);
    
    if (bytesRead > 0) {
      // Enviar chunk por BLE
      BLEH::sendChunk(buffer, bytesRead);
      
      totalSent += bytesRead;
      chunkNumber++;

      // Log de progreso cada 10 chunks o al final
      if (chunkNumber % 10 == 0 || totalSent >= fileSize) {
        float progress = (float)totalSent / (float)fileSize * 100.0;
        Serial.printf("[MAIN] Progreso: %.1f%% (%u/%u bytes, chunk #%u)\n", 
                     progress, totalSent, fileSize, chunkNumber);
      }

      // Pequeño delay para evitar saturar el buffer BLE
      delay(5);
    } else {
      break; // No hay más datos para leer
    }
  }

  file.close();

  // Enviar marca de fin de transferencia
  delay(10);
  BLEH::sendLine("FILE_END:" + filename + "," + String(totalSent));
  
  Serial.println("[MAIN] ✓ Transferencia completada");
  Serial.printf("[MAIN] Total enviado: %u bytes en %u chunks\n\n", totalSent, chunkNumber);
}
