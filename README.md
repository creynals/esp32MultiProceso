# SprinterONE v1.1 - Sistema de Transferencia de Archivos CSV vía BLE

Sistema completo para ESP32 que permite la transferencia de archivos CSV almacenados en tarjeta SD a dispositivos iOS/Android mediante Bluetooth Low Energy (BLE).

## 🚀 Características

- ✅ Comunicación BLE tipo UART con dispositivos iOS/Android
- ✅ Almacenamiento de datos en tarjeta SD (SPI o SD_MMC)
- ✅ Listado de archivos CSV disponibles
- ✅ Transferencia de archivos completos vía BLE con protocolo de chunks
- ✅ Validación de integridad (tamaño de archivo)
- ✅ Manejo robusto de errores
- ✅ Monitoreo de progreso en tiempo real

## 📁 Estructura del Proyecto

```
SprinterONE/
├── SprinterONE.ino          # Sketch principal de Arduino
├── Config.h                  # Configuración del sistema
├── BLE_Handler.h/cpp         # Gestor de comunicación BLE
├── SD_Manager.h/cpp          # Gestor de tarjeta SD
├── PROTOCOLO_TRANSFERENCIA.md # Documentación del protocolo
├── ejemplo_cliente_ios.swift  # Ejemplo de implementación iOS
└── README.md                 # Este archivo
```

## 🔧 Configuración Hardware

### Pines SD Card (Modo SPI)
En `Config.h`, ajusta los pines según tu hardware:

```cpp
#define SD_USE_SPI               1    // 1 para SPI, 0 para SD_MMC
#define SD_SPI_MOSI            23
#define SD_SPI_MISO            19
#define SD_SPI_SCK             18
#define SD_SPI_CS              5
```

### Modo SD_MMC
Para usar el modo SD_MMC (más rápido):

```cpp
#define SD_USE_SPI               0
#define SD_MOUNT_POINT         "/sdcard"
#define SDMMC_ONE_BIT          true
```

## 📡 Protocolo de Comunicación BLE

### UUIDs del Servicio
- **Service UUID**: `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`
- **RX Characteristic** (Write): `6E400002-B5A3-F393-E0A9-E50E24DCCA9E`
- **TX Characteristic** (Notify): `6E400003-B5A3-F393-E0A9-E50E24DCCA9E`

### Comandos Disponibles

#### 1. **PING** - Test de conexión
```
> PING
< PONG
```

#### 2. **READ_SD** - Listar archivos CSV
```
> READ_SD
< FILE:SPRINT_20241016_143022.csv,15234
< FILE:SPRINT_20241016_150145.csv,28945
< END_FILE_LIST
```

#### 3. **TRANSFER_FILE:nombre.csv** - Transferir archivo
```
> TRANSFER_FILE:SPRINT_20241016_143022.csv
< FILE_START:SPRINT_20241016_143022.csv,15234
< [datos binarios en chunks de 180 bytes]
< FILE_END:SPRINT_20241016_143022.csv,15234
```

#### 4. Otros comandos
- `INFO` - Información del dispositivo
- `VERSION` - Versión del firmware
- `STATUS` - Estado del sistema
- `ECHO:mensaje` - Echo test

## 🔄 Flujo de Transferencia de Archivos

1. **Listar archivos disponibles**
   ```cpp
   // Enviar: READ_SD
   // Recibir lista de archivos con sus tamaños
   ```

2. **Solicitar transferencia**
   ```cpp
   // Enviar: TRANSFER_FILE:nombre_archivo.csv
   // El ESP32 valida que el archivo existe
   ```

3. **Recibir archivo**
   ```cpp
   // 1. FILE_START con nombre y tamaño total
   // 2. Chunks de datos (180 bytes cada uno)
   // 3. FILE_END con confirmación
   ```

4. **Validar integridad**
   ```cpp
   // Comparar bytes recibidos con tamaño anunciado
   ```

## 📊 Formato de Archivos CSV

Los archivos generados tienen el siguiente formato:

**Encabezado:**
```csv
TIME_MS,CADENCIA_RPM,ODO_M,VEL_KMH,GX_DPS,GY_DPS,GZ_DPS,AX_G,AY_G,AZ_G
```

**Datos de ejemplo:**
```csv
1000,85.50,0.00,0.00,0.12,-0.05,0.03,0.001,0.002,-0.998
1010,86.20,0.05,1.80,0.15,-0.04,0.02,0.003,0.001,-0.997
```

## ⚙️ Instalación

### 1. Requisitos
- Arduino IDE 1.8+ o PlatformIO
- ESP32 Board Support
- Librería NimBLE-Arduino

### 2. Instalar Librería NimBLE
```bash
# En Arduino IDE:
# Sketch -> Include Library -> Manage Libraries
# Buscar: "NimBLE-Arduino" por h2zero
```

### 3. Configurar Placa
```
Herramientas -> Placa -> ESP32 Arduino -> ESP32 Dev Module
```

### 4. Subir Código
1. Abrir `SprinterONE.ino`
2. Ajustar pines en `Config.h` según tu hardware
3. Compilar y subir al ESP32

## 📱 Implementación del Cliente

### iOS/Swift
Consulta el archivo `ejemplo_cliente_ios.swift` para una implementación completa.

**Uso básico:**
```swift
let bleManager = BLEFileTransferManager()

// Solicitar lista de archivos
bleManager.requestFileList()

// Descargar archivo específico
bleManager.requestFile(filename: "SPRINT_20241016_143022.csv")

// Callbacks
bleManager.onFileReceived = { filename, data in
    print("Archivo recibido: \(filename)")
}
```

### Android/Kotlin
Similar a iOS usando las APIs de Bluetooth LE de Android.

## 🐛 Manejo de Errores

El sistema maneja los siguientes errores:

- `ERROR:SD_NOT_MOUNTED` - SD no está disponible
- `ERROR:FILE_NOT_FOUND` - Archivo no existe
- `ERROR:FILE_EMPTY` - Archivo vacío
- `ERROR:CANNOT_OPEN_FILE` - No se puede abrir el archivo

## 🔍 Depuración

### Monitor Serial
El ESP32 imprime información detallada en el Serial Monitor (115200 baud):

```
[BLE] init
[BLE] service started
[BLE] advertising started
[SD] Using SPI backend
[SD] Mounted over SPI @ 20000000 Hz
[MAIN] Setup completado

┌─────────────────────────────────
│ Comando recibido: TRANSFER_FILE:test.csv
└─────────────────────────────────
[MAIN] Iniciando transferencia de archivo: test.csv
[MAIN] Tamaño del archivo: 15234 bytes
[MAIN] Progreso: 50.0% (7617/15234 bytes, chunk #42)
[MAIN] ✓ Transferencia completada
```

### Tips de Depuración
1. Verificar conexión BLE con comando `PING`
2. Probar listado de archivos con `READ_SD`
3. Verificar que la SD esté correctamente montada
4. Comprobar que el archivo existe antes de transferir

## ⚡ Rendimiento

- **MTU**: 185 bytes
- **Tamaño de chunk**: 180 bytes
- **Velocidad aproximada**: 18 KB/s
- **Delay entre chunks**: 5ms
- **Tamaño máximo recomendado**: 500 KB por archivo

### Tiempos estimados:
- 10 KB → ~1 segundo
- 100 KB → ~6 segundos
- 500 KB → ~30 segundos

## 🔒 Seguridad

- Los archivos solo se pueden leer desde el directorio `/RUNS`
- No se permite acceso a otros directorios del sistema
- Validación de nombres de archivo antes de abrir

## 📝 Notas de Desarrollo

### Mejoras Futuras
- [ ] Compresión de archivos antes de transferir
- [ ] Reanudación de transferencias interrumpidas
- [ ] Transferencia de múltiples archivos en batch
- [ ] Checksum MD5 para validación de integridad
- [ ] Eliminación de archivos remotos
- [ ] Pausa/reanudación de transferencias

### Limitaciones Conocidas
- BLE tiene menor velocidad que WiFi/HTTP
- Archivos muy grandes (>1MB) pueden tardar varios minutos
- La conexión debe mantenerse estable durante toda la transferencia

## 📄 Licencia

Este código es parte del proyecto SprinterONE.

## 🤝 Contribuciones

Para reportar bugs o sugerir mejoras, por favor documenta:
1. Hardware utilizado (modelo ESP32, tipo de SD)
2. Pasos para reproducir el problema
3. Logs del Serial Monitor
4. Dispositivo cliente (iOS/Android, versión)

---

**Desarrollado para SprinterONE v1.1**
