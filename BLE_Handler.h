#pragma once
#include <Arduino.h>

namespace BLEH {
  void begin();
  void loop();
  bool availableLine();
  String readLine();

  void send(const String& s);
  void sendLine(const String& s);
  
  // Nuevas funciones para transferencia de archivos
  void sendChunk(const uint8_t* data, size_t len);
  bool isConnected();
}
