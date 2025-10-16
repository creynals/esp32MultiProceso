# 🚀 Inicio Rápido - Transferencia de Archivos CSV vía BLE

## 📋 Requisitos Previos

### Hardware:
- ✅ ESP32 (cualquier modelo con BLE)
- ✅ Tarjeta microSD
- ✅ Módulo lector SD (SPI o SD_MMC)
- ✅ Cables de conexión

### Software:
- ✅ Arduino IDE 1.8+ o PlatformIO
- ✅ Librería NimBLE-Arduino
- ✅ Driver USB-Serial para ESP32

## ⚡ Instalación en 5 Pasos

### 1️⃣ Instalar Librería NimBLE

**Opción A - Arduino IDE:**
```
Sketch → Include Library → Manage Libraries
Buscar: "NimBLE-Arduino" 
Instalar la versión de "h2zero"
```

**Opción B - PlatformIO:**
```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps = 
    h2zero/NimBLE-Arduino@^1.4.1
```

### 2️⃣ Configurar Hardware

**Conexiones SD Card (Modo SPI):**
```
SD Card          ESP32
---------        -----
MOSI     →→→     GPIO 23
MISO     ←←←     GPIO 19
SCK      →→→     GPIO 18
CS       →→→     GPIO 5
VCC      →→→     3.3V
GND      →→→     GND
```

**⚠️ Importante:** 
- Usar 3.3V (NO 5V)
- Agregar capacitor de 10µF entre VCC y GND para estabilidad

### 3️⃣ Ajustar Configuración

Edita `Config.h` según tu hardware:

```cpp
// Pines SD Card
#define SD_SPI_MOSI  23  // ← Ajusta aquí
#define SD_SPI_MISO  19  // ← Ajusta aquí
#define SD_SPI_SCK   18  // ← Ajusta aquí
#define SD_SPI_CS    5   // ← Ajusta aquí
```

### 4️⃣ Preparar SD Card

1. Formatear SD en **FAT32**
2. Crear carpeta `/RUNS`
3. Copiar archivos CSV de prueba

**Estructura esperada:**
```
📁 SD Card (FAT32)
  └── 📁 RUNS
      ├── 📄 SPRINT_20241016_143022.csv
      ├── 📄 SPRINT_20241016_150145.csv
      └── 📄 ...
```

### 5️⃣ Subir Código

1. Abrir `SprinterONE.ino` en Arduino IDE
2. Seleccionar placa: `Tools → Board → ESP32 Dev Module`
3. Configurar puerto: `Tools → Port → COMx` (o `/dev/ttyUSB0`)
4. Velocidad: `115200 baud`
5. Click en **Upload** ⬆️

## ✅ Verificación

### Abrir Serial Monitor (115200 baud):

Deberías ver:
```
=================================
SprinterONE v1.1 - Echo Mode
=================================

[BLE] init
[BLE] service started
[BLE] advertising started
[SD] Using SPI backend
[SD] Mounted over SPI @ 20000000 Hz
Card type: SDHC/SDXC
Card size: 7.40 GB
[MAIN] Setup completado
[MAIN] Esperando comandos via BLE...
```

✅ **Si ves esto → ¡Todo funciona!**

❌ **Si hay errores:**
- `[SD] mount FAILED` → Revisar conexiones SD
- `[SD] Not mounted` → Verificar que SD está en FAT32
- `[BLE] init failed` → Reiniciar ESP32

## 📱 Conectar desde Móvil

### iOS (Ejemplo con app LightBlue):

1. Abrir LightBlue
2. Buscar "SprinterONE"
3. Conectar
4. Buscar servicio: `6E400001-...`
5. Habilitar Notify en característica TX: `6E400003-...`
6. Escribir en característica RX: `6E400002-...`

**Primer comando:** `PING\n`  
**Respuesta esperada:** `PONG\n`

### Python (Desde PC):

```bash
# Instalar dependencias
pip install bleak

# Ejecutar cliente de prueba
python test_client.py
```

## 🎯 Primeras Pruebas

### Test 1: PING
```
Enviar:  PING
Recibir: PONG
```

### Test 2: Listar Archivos
```
Enviar:  READ_SD
Recibir: FILE:nombre.csv,tamaño
         FILE:nombre2.csv,tamaño
         END_FILE_LIST
```

### Test 3: Descargar Archivo
```
Enviar:  TRANSFER_FILE:nombre.csv
Recibir: FILE_START:nombre.csv,tamaño
         [chunks de datos binarios]
         FILE_END:nombre.csv,tamaño
```

## 🔧 Troubleshooting Rápido

### ❌ No aparece "SprinterONE"

**Soluciones:**
1. Verificar que BLE esté encendido en el móvil
2. Reiniciar ESP32
3. Verificar log: `[BLE] advertising started`
4. Probar con app BLE Scanner

### ❌ SD no monta

**Soluciones:**
1. Verificar que SD está en FAT32 (no exFAT)
2. Usar SD de máximo 32GB
3. Revisar conexiones de pines
4. Verificar voltaje (debe ser 3.3V)

### ❌ Archivo no se transfiere

**Soluciones:**
1. Verificar que archivo existe en `/RUNS/`
2. Nombre debe terminar en `.csv`
3. Verificar espacio disponible en móvil
4. Mantener distancia < 5 metros

### ❌ Datos corruptos

**Soluciones:**
1. Reducir velocidad SPI de SD
2. Aumentar delay entre chunks (en código)
3. Verificar calidad de conexión BLE
4. Probar con archivo más pequeño

## 📚 Documentación Adicional

- 📖 **README.md** - Documentación completa
- 🔧 **PROTOCOLO_TRANSFERENCIA.md** - Especificación del protocolo
- 📋 **GUIA_PRUEBAS.md** - Suite completa de pruebas
- 📝 **RESUMEN_CAMBIOS.md** - Changelog detallado
- 💻 **ejemplo_cliente_ios.swift** - Código Swift completo

## 🆘 Soporte

### Si nada funciona:

1. **Verificar hardware:**
   ```
   - ¿SD insertada correctamente?
   - ¿Conexiones firmes?
   - ¿Voltaje correcto (3.3V)?
   ```

2. **Verificar software:**
   ```
   - ¿Librería NimBLE instalada?
   - ¿Código compiló sin errores?
   - ¿Serial Monitor a 115200 baud?
   ```

3. **Logs útiles:**
   ```
   - Copiar todo el Serial Monitor
   - Anotar modelo de ESP32
   - Anotar tamaño/tipo de SD
   ```

## 🎉 ¡Listo para Usar!

Una vez funcionando, puedes:

✅ Listar archivos CSV en la SD  
✅ Transferir archivos completos vía BLE  
✅ Validar integridad de datos  
✅ Monitorear progreso en tiempo real  

---

**Próximos pasos:**
1. Implementar app móvil con UI
2. Agregar compresión de archivos
3. Implementar reanudación de transferencias

**¿Preguntas?** Consulta la documentación completa en README.md

---

**SprinterONE v1.1** - Sistema de Transferencia de Archivos CSV vía BLE 🚀
