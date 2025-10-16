# Guía de Pruebas - Transferencia de Archivos CSV vía BLE

## 🧪 Preparación del Entorno de Pruebas

### 1. Hardware Necesario
- ✅ ESP32 (cualquier modelo con BLE)
- ✅ Tarjeta microSD con archivos CSV de prueba
- ✅ Lector SD (SPI o SD_MMC según configuración)
- ✅ Dispositivo iOS o Android con BLE

### 2. Configuración Inicial

#### Subir código al ESP32:
```bash
# 1. Abrir Arduino IDE
# 2. Seleccionar placa ESP32
# 3. Configurar velocidad: 115200 baud
# 4. Subir SprinterONE.ino
```

#### Verificar conexiones SD:
```cpp
// En Config.h, verificar pines según tu hardware:
#define SD_SPI_MOSI  23  // Ajusta según tu conexión
#define SD_SPI_MISO  19
#define SD_SPI_SCK   18
#define SD_SPI_CS    5
```

### 3. Crear Archivos de Prueba

Copia archivos CSV de ejemplo en la SD dentro del directorio `/RUNS`:

```
/RUNS/
  ├── SPRINT_20241016_143022.csv  (pequeño: ~5 KB)
  ├── SPRINT_20241016_150145.csv  (mediano: ~50 KB)
  └── SPRINT_20241016_160530.csv  (grande: ~200 KB)
```

## 📝 Suite de Pruebas

### Prueba 1: Verificar Conexión BLE ✅

**Objetivo**: Confirmar que el ESP32 está anunciando y acepta conexiones.

**Pasos**:
1. Abrir Serial Monitor (115200 baud)
2. Verificar mensajes de inicio:
   ```
   [BLE] init
   [BLE] service started
   [BLE] advertising started
   ```
3. Desde la app móvil, buscar "SprinterONE"
4. Conectar al dispositivo
5. Enviar comando: `PING`
6. Esperar respuesta: `PONG`

**Resultado Esperado**:
```
> PING
< PONG
```

**Logs Esperados**:
```
┌─────────────────────────────────
│ Comando recibido: PING
└─────────────────────────────────
[MAIN] PING recibido, respondiendo PONG
[MAIN] Respuesta enviada
```

---

### Prueba 2: Verificar Montaje de SD ✅

**Objetivo**: Confirmar que la SD está correctamente montada.

**Pasos**:
1. Verificar en Serial Monitor al inicio:
   ```
   [SD] Using SPI backend
   [SD] Mounted over SPI @ 20000000 Hz
   Card type: SDHC/SDXC
   Card size: 7.40 GB
   ```

**Si falla**:
- Verificar conexiones de pines
- Probar con diferentes frecuencias (ver SD_Manager.cpp)
- Verificar que la SD esté formateada en FAT32

---

### Prueba 3: Listar Archivos en SD ✅

**Objetivo**: Obtener lista de archivos CSV disponibles.

**Pasos**:
1. Enviar comando: `READ_SD`
2. Recibir lista de archivos
3. Verificar marca de fin

**Resultado Esperado**:
```
> READ_SD
< FILE:SPRINT_20241016_143022.csv,5234
< FILE:SPRINT_20241016_150145.csv,52891
< FILE:SPRINT_20241016_160530.csv,198456
< END_FILE_LIST
```

**Logs Esperados**:
```
[MAIN] READ_SD solicitado
[MAIN] Listando archivos...
[MAIN] -> FILE:SPRINT_20241016_143022.csv,5234
[MAIN] -> FILE:SPRINT_20241016_150145.csv,52891
[MAIN] -> FILE:SPRINT_20241016_160530.csv,198456
[MAIN] Lista de archivos enviada
```

**Validaciones**:
- ✅ Cada línea empieza con "FILE:"
- ✅ Formato: `FILE:nombre,tamaño`
- ✅ Termina con "END_FILE_LIST"
- ✅ Solo archivos .csv listados

---

### Prueba 4: Transferir Archivo Pequeño (< 10 KB) ✅

**Objetivo**: Transferir un archivo pequeño completamente.

**Pasos**:
1. Enviar: `TRANSFER_FILE:SPRINT_20241016_143022.csv`
2. Esperar `FILE_START`
3. Recibir chunks de datos
4. Esperar `FILE_END`
5. Validar tamaño

**Resultado Esperado**:
```
> TRANSFER_FILE:SPRINT_20241016_143022.csv
< FILE_START:SPRINT_20241016_143022.csv,5234
< [datos binarios en chunks de 180 bytes]
< FILE_END:SPRINT_20241016_143022.csv,5234
```

**Logs Esperados**:
```
[MAIN] TRANSFER_FILE solicitado: SPRINT_20241016_143022.csv
[MAIN] Iniciando transferencia de archivo: SPRINT_20241016_143022.csv
[MAIN] Tamaño del archivo: 5234 bytes
[MAIN] Progreso: 100.0% (5234/5234 bytes, chunk #30)
[MAIN] ✓ Transferencia completada
[MAIN] Total enviado: 5234 bytes en 30 chunks
```

**Validaciones**:
- ✅ Bytes recibidos = tamaño anunciado
- ✅ Contenido del archivo es válido CSV
- ✅ No hay corrupción de datos

**Código de Validación (iOS)**:
```swift
bleManager.onFileReceived = { filename, data in
    // Validar tamaño
    print("Recibido: \(data.count) bytes")
    
    // Validar contenido CSV
    if let csv = String(data: data, encoding: .utf8) {
        let lines = csv.split(separator: "\n")
        print("CSV válido con \(lines.count) líneas")
    }
}
```

---

### Prueba 5: Transferir Archivo Mediano (~50 KB) ✅

**Objetivo**: Probar transferencia de archivo más grande.

**Pasos**: Igual que Prueba 4, pero con archivo de ~50 KB

**Tiempo Esperado**: ~3-4 segundos

**Logs Esperados** (progreso cada 10 chunks):
```
[MAIN] Progreso: 33.2% (17000/52891 bytes, chunk #95)
[MAIN] Progreso: 65.8% (34800/52891 bytes, chunk #194)
[MAIN] Progreso: 98.6% (52160/52891 bytes, chunk #290)
[MAIN] Progreso: 100.0% (52891/52891 bytes, chunk #294)
[MAIN] ✓ Transferencia completada
```

---

### Prueba 6: Manejo de Errores - Archivo Inexistente ❌

**Objetivo**: Verificar manejo de errores.

**Pasos**:
1. Enviar: `TRANSFER_FILE:archivo_que_no_existe.csv`
2. Esperar mensaje de error

**Resultado Esperado**:
```
> TRANSFER_FILE:archivo_que_no_existe.csv
< ERROR:FILE_NOT_FOUND
```

**Logs Esperados**:
```
[MAIN] TRANSFER_FILE solicitado: archivo_que_no_existe.csv
[MAIN] Error: Archivo no encontrado: archivo_que_no_existe.csv
```

---

### Prueba 7: Manejo de Errores - SD No Montada ❌

**Objetivo**: Verificar comportamiento sin SD.

**Pasos**:
1. Desconectar la SD (o comentar `SDM::begin()` en setup)
2. Reiniciar ESP32
3. Enviar: `READ_SD`
4. Enviar: `TRANSFER_FILE:cualquier.csv`

**Resultado Esperado**:
```
> READ_SD
< ERROR:SD_NOT_MOUNTED

> TRANSFER_FILE:cualquier.csv
< ERROR:SD_NOT_MOUNTED
```

---

### Prueba 8: Interrupción de Transferencia 🔌

**Objetivo**: Verificar comportamiento al perder conexión.

**Pasos**:
1. Iniciar transferencia de archivo grande
2. Durante la transferencia, desconectar BLE desde el móvil
3. Verificar logs en ESP32

**Logs Esperados**:
```
[MAIN] Progreso: 45.2% (90000/198456 bytes, chunk #500)
[MAIN] Error: Conexión BLE perdida durante transferencia
```

**Validación**:
- ✅ ESP32 detecta desconexión
- ✅ Cierra archivo correctamente
- ✅ Vuelve a anunciar automáticamente

---

### Prueba 9: Transferencias Consecutivas ✅

**Objetivo**: Probar múltiples transferencias seguidas.

**Pasos**:
1. Transferir archivo A
2. Esperar `FILE_END`
3. Inmediatamente transferir archivo B
4. Esperar `FILE_END`
5. Transferir archivo C

**Validación**:
- ✅ Cada transferencia completa correctamente
- ✅ No hay mezcla de datos entre archivos
- ✅ Memoria se libera correctamente entre transferencias

---

### Prueba 10: Estrés - Archivo Grande (~200 KB) 💪

**Objetivo**: Probar transferencia de archivo grande.

**Tiempo Esperado**: ~12-15 segundos

**Pasos**:
1. Enviar: `TRANSFER_FILE:SPRINT_20241016_160530.csv`
2. Monitorear progreso
3. Validar integridad al finalizar

**Logs Esperados** (muestra):
```
[MAIN] Tamaño del archivo: 198456 bytes
[MAIN] Progreso: 9.1% (18000/198456 bytes, chunk #100)
[MAIN] Progreso: 18.1% (36000/198456 bytes, chunk #200)
[MAIN] Progreso: 27.2% (54000/198456 bytes, chunk #300)
...
[MAIN] Progreso: 100.0% (198456/198456 bytes, chunk #1103)
[MAIN] ✓ Transferencia completada
[MAIN] Total enviado: 198456 bytes en 1103 chunks
```

---

## 🔍 Comandos de Debug Útiles

### Desde Serial Monitor del ESP32:

```cpp
// No hay comandos directos, pero puedes modificar el código para:

// 1. Listar archivos manualmente:
void debug_listFiles() {
  auto cb = [](const String& n, unsigned int s) {
    Serial.printf("- %s (%u bytes)\n", n.c_str(), s);
  };
  SDM::listFiles(cb);
}

// 2. Verificar tamaño de archivo:
void debug_checkFile(String name) {
  size_t sz = SDM::getFileSize(name);
  Serial.printf("Tamaño de %s: %u bytes\n", name.c_str(), sz);
}

// 3. Ver estado de memoria:
void debug_memory() {
  Serial.printf("Free heap: %u bytes\n", ESP.getFreeHeap());
}
```

### Desde App Móvil:

```
# Test básico de conexión
PING

# Obtener info del dispositivo
INFO
VERSION
STATUS

# Echo test
ECHO:Hola Mundo

# Operaciones con archivos
READ_SD
TRANSFER_FILE:nombre.csv
```

---

## 📊 Métricas de Rendimiento

### Registro de Resultados:

| Tamaño | Chunks | Tiempo | Velocidad | Resultado |
|--------|--------|--------|-----------|-----------|
| 5 KB   | ~30    | ~0.5s  | ~10 KB/s  | ✅        |
| 50 KB  | ~280   | ~3.5s  | ~14 KB/s  | ✅        |
| 200 KB | ~1112  | ~13s   | ~15 KB/s  | ✅        |

### Factores que Afectan el Rendimiento:
- Distancia entre dispositivos
- Interferencias BLE en el entorno
- Capacidad del dispositivo móvil
- Velocidad de lectura de la SD

---

## ✅ Checklist de Pruebas

### Funcionalidad Básica:
- [ ] Conexión BLE establecida
- [ ] PING/PONG funciona
- [ ] SD montada correctamente
- [ ] Listado de archivos funciona
- [ ] Transferencia básica funciona

### Transferencias:
- [ ] Archivo pequeño (< 10 KB)
- [ ] Archivo mediano (~50 KB)
- [ ] Archivo grande (~200 KB)
- [ ] Progreso reportado correctamente
- [ ] Tamaño validado correctamente

### Manejo de Errores:
- [ ] Archivo no encontrado detectado
- [ ] SD no montada detectada
- [ ] Desconexión durante transferencia manejada
- [ ] Errores reportados correctamente

### Estabilidad:
- [ ] Múltiples transferencias consecutivas
- [ ] Reconexión después de desconexión
- [ ] Sin fugas de memoria
- [ ] Sin corrupción de datos

---

## 🐛 Troubleshooting

### Problema: No se encuentra el dispositivo BLE

**Solución**:
1. Verificar que BLE está encendido en el móvil
2. Reiniciar ESP32
3. Verificar logs: `[BLE] advertising started`
4. Probar con app de escaneo BLE genérica

### Problema: SD no monta

**Solución**:
1. Verificar conexiones de pines
2. Verificar que SD está formateada en FAT32
3. Probar con SD de menor capacidad (< 32 GB)
4. Reducir frecuencia SPI en Config.h

### Problema: Transferencia se corta

**Solución**:
1. Reducir tamaño de chunk (probar con 128 bytes)
2. Aumentar delay entre chunks (probar con 10ms)
3. Verificar estabilidad de conexión BLE
4. Reducir distancia entre dispositivos

### Problema: Datos corruptos

**Solución**:
1. Verificar MTU configurado (debe ser >= 185)
2. Verificar encoding del archivo (UTF-8)
3. Comparar hash del archivo original vs recibido
4. Revisar implementación del cliente

---

## 📝 Reporte de Pruebas

### Plantilla de Reporte:

```
Fecha: _______________
Tester: _______________
Hardware: ESP32 _____________ + SD _____________
Dispositivo Móvil: _____________

RESULTADOS:
[ ] Prueba 1: Conexión BLE         - ✅/❌
[ ] Prueba 2: Montaje SD           - ✅/❌
[ ] Prueba 3: Listar archivos      - ✅/❌
[ ] Prueba 4: Archivo pequeño      - ✅/❌
[ ] Prueba 5: Archivo mediano      - ✅/❌
[ ] Prueba 6: Error archivo inexistente - ✅/❌
[ ] Prueba 7: Error SD no montada  - ✅/❌
[ ] Prueba 8: Interrupción         - ✅/❌
[ ] Prueba 9: Consecutivas         - ✅/❌
[ ] Prueba 10: Archivo grande      - ✅/❌

OBSERVACIONES:
_________________________________________________
_________________________________________________

PROBLEMAS ENCONTRADOS:
_________________________________________________
_________________________________________________
```

---

**¡Buenas pruebas!** 🚀
