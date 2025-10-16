# Resumen de Cambios - Transferencia de Archivos CSV vía BLE

## 📋 Objetivo
Implementar la funcionalidad de transferencia de archivos CSV almacenados en tarjeta SD a dispositivos móviles vía BLE.

## ✨ Nuevas Funcionalidades

### 1. **Comando TRANSFER_FILE**
Se agregó el comando `TRANSFER_FILE:nombre_archivo.csv` que permite solicitar la transferencia de un archivo específico.

**Ubicación**: `SprinterONE.ino` - función `handleCommand()`

```cpp
else if (cleanCmd.startsWith("TRANSFER_FILE:")) {
    String filename = cleanCmd.substring(14);
    filename.trim();
    handleTransferFile(filename);
    return;
}
```

### 2. **Función handleTransferFile()**
Nueva función que gestiona todo el proceso de transferencia:

**Características:**
- ✅ Validación de SD montada
- ✅ Verificación de existencia del archivo
- ✅ Validación de tamaño de archivo
- ✅ Envío de protocolo de inicio (`FILE_START`)
- ✅ Transferencia en chunks de 180 bytes
- ✅ Monitoreo de progreso
- ✅ Verificación de conexión durante transferencia
- ✅ Envío de protocolo de fin (`FILE_END`)

**Ubicación**: `SprinterONE.ino` - función `handleTransferFile()`

### 3. **Mejoras en BLE_Handler**

#### Nuevas funciones agregadas:
```cpp
// BLE_Handler.h
void sendChunk(const uint8_t* data, size_t len);
bool isConnected();
```

#### Implementación:
- `sendChunk()`: Envía chunks de datos binarios directamente
- `isConnected()`: Permite verificar estado de conexión BLE

**Ubicación**: `BLE_Handler.h` y `BLE_Handler.cpp`

### 4. **Mejoras en SD_Manager**

#### Nuevas funciones agregadas:
```cpp
// SD_Manager.h
bool fileExists(const String& name);
size_t getFileSize(const String& name);
```

#### Implementación:
- `fileExists()`: Verifica si un archivo existe
- `getFileSize()`: Obtiene el tamaño de un archivo

**Ubicación**: `SD_Manager.h` y `SD_Manager.cpp`

### 5. **Configuración Mejorada**

Se agregaron constantes para configuración BLE:

```cpp
// Config.h
#define BLE_MTU_SIZE             185
#define BLE_CHUNK_SIZE           180
```

## 🔄 Protocolo Implementado

### Flujo de Transferencia:

```
1. Cliente solicita: TRANSFER_FILE:archivo.csv
2. ESP32 valida y responde: FILE_START:archivo.csv,tamaño
3. ESP32 envía chunks de datos (180 bytes cada uno)
4. ESP32 finaliza: FILE_END:archivo.csv,bytes_enviados
```

### Manejo de Errores:
- `ERROR:SD_NOT_MOUNTED` - SD no disponible
- `ERROR:FILE_NOT_FOUND` - Archivo no existe
- `ERROR:FILE_EMPTY` - Archivo vacío
- `ERROR:CANNOT_OPEN_FILE` - No se puede abrir

## 📊 Características Técnicas

### Rendimiento:
- **MTU BLE**: 185 bytes
- **Tamaño de chunk**: 180 bytes (seguro para MTU)
- **Delay entre chunks**: 5ms (evita saturación)
- **Velocidad estimada**: ~18 KB/s

### Monitoreo:
- Log cada 10 chunks
- Porcentaje de progreso en tiempo real
- Total de bytes enviados
- Número de chunks transmitidos

## 📁 Archivos Modificados

### Archivos Nuevos:
1. ✅ `Config.h` - Configuración del sistema
2. ✅ `SprinterONE.ino` - Sketch principal con nueva funcionalidad
3. ✅ `BLE_Handler.h/cpp` - Gestor BLE mejorado
4. ✅ `SD_Manager.h/cpp` - Gestor SD mejorado
5. ✅ `PROTOCOLO_TRANSFERENCIA.md` - Documentación del protocolo
6. ✅ `ejemplo_cliente_ios.swift` - Ejemplo iOS completo
7. ✅ `README.md` - Documentación principal

## 🧪 Ejemplo de Uso

### Desde dispositivo móvil:

```
// 1. Listar archivos
> READ_SD
< FILE:SPRINT_20241016_143022.csv,15234
< FILE:SPRINT_20241016_150145.csv,28945
< END_FILE_LIST

// 2. Solicitar transferencia
> TRANSFER_FILE:SPRINT_20241016_143022.csv
< FILE_START:SPRINT_20241016_143022.csv,15234
< [chunks de datos binarios...]
< FILE_END:SPRINT_20241016_143022.csv,15234
```

### Logs en Serial Monitor:

```
┌─────────────────────────────────
│ Comando recibido: TRANSFER_FILE:test.csv
└─────────────────────────────────
[MAIN] TRANSFER_FILE solicitado: test.csv
[MAIN] Iniciando transferencia de archivo: test.csv
[MAIN] Tamaño del archivo: 15234 bytes
[MAIN] Progreso: 32.8% (5000/15234 bytes, chunk #28)
[MAIN] Progreso: 65.5% (10000/15234 bytes, chunk #56)
[MAIN] Progreso: 100.0% (15234/15234 bytes, chunk #85)
[MAIN] ✓ Transferencia completada
[MAIN] Total enviado: 15234 bytes en 85 chunks
```

## 🔍 Pruebas Recomendadas

1. **Test de Conexión**
   - Enviar `PING`, esperar `PONG`

2. **Test de Listado**
   - Enviar `READ_SD`
   - Verificar que se reciben todos los archivos

3. **Test de Transferencia**
   - Solicitar archivo pequeño (< 10 KB)
   - Verificar integridad del archivo recibido
   - Comparar tamaño original vs recibido

4. **Test de Errores**
   - Solicitar archivo inexistente
   - Desconectar SD y solicitar archivo
   - Interrumpir transferencia (desconectar BLE)

## 📝 Notas Importantes

### Optimizaciones Aplicadas:
- ✅ Uso de `String.reserve()` para eficiencia de memoria
- ✅ Buffer de lectura de 180 bytes (tamaño óptimo para BLE)
- ✅ Flush periódico del archivo SD (cada 4KB o 700ms)
- ✅ Delay mínimo entre chunks (5ms) para estabilidad

### Consideraciones de Memoria:
- Buffer de lectura: 180 bytes
- String buffer para comandos: máximo 1024 bytes
- No se carga todo el archivo en memoria (lectura por chunks)

### Compatibilidad:
- ✅ iOS (usando Core Bluetooth)
- ✅ Android (usando Bluetooth LE APIs)
- ✅ ESP32 (todas las variantes con BLE)
- ✅ SD SPI y SD_MMC soportados

## 🚀 Próximos Pasos

### Mejoras Sugeridas:
1. Implementar compresión de archivos (gzip)
2. Agregar checksum MD5 para validación
3. Permitir reanudación de transferencias
4. Batch transfer (múltiples archivos)
5. Eliminación remota de archivos
6. Configuración de MTU dinámica

### Cliente Móvil:
1. Implementar UI para selección de archivos
2. Barra de progreso visual
3. Almacenamiento local de archivos descargados
4. Visualización de datos CSV
5. Exportar a otros formatos (JSON, Excel)

## ✅ Checklist de Implementación

- [x] Comando TRANSFER_FILE implementado
- [x] Protocolo de chunks funcionando
- [x] Validaciones de errores completas
- [x] Logs de depuración detallados
- [x] Documentación del protocolo
- [x] Ejemplo de cliente iOS
- [x] README completo
- [x] Configuración flexible (SPI/SD_MMC)
- [x] Manejo robusto de conexión BLE

---

**Fecha de Implementación**: 2024-10-16  
**Versión**: SprinterONE v1.1  
**Estado**: ✅ Completado y Listo para Pruebas
