# Protocolo de Transferencia de Archivos CSV vía BLE

## Descripción General

Este documento describe el protocolo implementado para transferir archivos CSV almacenados en la tarjeta SD del ESP32 a un dispositivo iOS/Android vía BLE.

## Comandos Disponibles

### 1. Listar Archivos en SD
**Comando:** `READ_SD`

**Respuesta:**
```
FILE:nombre_archivo1.csv,tamaño_bytes
FILE:nombre_archivo2.csv,tamaño_bytes
...
END_FILE_LIST
```

**Ejemplo:**
```
> READ_SD
< FILE:SPRINT_20241016_143022.csv,15234
< FILE:SPRINT_20241016_150145.csv,28945
< END_FILE_LIST
```

### 2. Transferir Archivo Específico
**Comando:** `TRANSFER_FILE:nombre_archivo.csv`

**Protocolo de Transferencia:**

1. **Inicio de Transferencia:**
   ```
   FILE_START:nombre_archivo.csv,tamaño_total_bytes
   ```

2. **Datos del Archivo:**
   - Se envían chunks de datos binarios de hasta 180 bytes
   - Los chunks se envían directamente (sin formato de texto)
   - El receptor debe concatenar todos los chunks recibidos

3. **Fin de Transferencia:**
   ```
   FILE_END:nombre_archivo.csv,bytes_enviados
   ```

**Ejemplo completo:**
```
> TRANSFER_FILE:SPRINT_20241016_143022.csv
< FILE_START:SPRINT_20241016_143022.csv,15234
< [chunk binario 1 - 180 bytes]
< [chunk binario 2 - 180 bytes]
< ...
< [chunk binario N - bytes restantes]
< FILE_END:SPRINT_20241016_143022.csv,15234
```

## Manejo de Errores

### Errores Posibles:
- `ERROR:SD_NOT_MOUNTED` - La tarjeta SD no está montada
- `ERROR:FILE_NOT_FOUND` - El archivo solicitado no existe
- `ERROR:FILE_EMPTY` - El archivo está vacío o no se puede leer
- `ERROR:CANNOT_OPEN_FILE` - No se pudo abrir el archivo

## Otros Comandos Disponibles

### PING
**Comando:** `PING`
**Respuesta:** `PONG`

### INFO
**Comando:** `INFO`
**Respuesta:** `DEVICE:SprinterONE,VERSION:1.1,STATUS:OK`

### VERSION
**Comando:** `VERSION`
**Respuesta:** `Firmware VERSION:1.1,Lenguaje:Spanish`

### STATUS
**Comando:** `STATUS`
**Respuesta:** `STATUS:OK`

### ECHO
**Comando:** `ECHO:mensaje`
**Respuesta:** `ECHO_REPLY:mensaje`

## Consideraciones de Implementación

### ESP32 (lado servidor):
- MTU configurado a 185 bytes
- Tamaño de chunk: 180 bytes (seguro para MTU de 185)
- Delay de 5ms entre chunks para evitar saturación del buffer BLE
- Verificación de conexión durante la transferencia

### Cliente iOS/Android:
1. Enviar comando `READ_SD` para obtener lista de archivos
2. Parsear respuesta para obtener nombres y tamaños
3. Enviar `TRANSFER_FILE:nombre.csv` para solicitar archivo específico
4. Esperar `FILE_START` para confirmar inicio
5. Recibir y concatenar todos los chunks de datos
6. Esperar `FILE_END` para confirmar fin de transferencia
7. Validar que bytes recibidos coincidan con el tamaño anunciado

## Formato de Archivos CSV

Los archivos CSV generados tienen el siguiente formato:

**Encabezado:**
```
TIME_MS,CADENCIA_RPM,ODO_M,VEL_KMH,GX_DPS,GY_DPS,GZ_DPS,AX_G,AY_G,AZ_G
```

**Datos (ejemplo):**
```
1000,85.50,0.00,0.00,0.12,-0.05,0.03,0.001,0.002,-0.998
1010,86.20,0.05,1.80,0.15,-0.04,0.02,0.003,0.001,-0.997
...
```

## Rendimiento

- **Velocidad de transferencia:** Aproximadamente 18 KB/s (dependiendo del dispositivo BLE)
- **Tamaño máximo recomendado por archivo:** 500 KB
- **Tiempo estimado para 100 KB:** ~5-6 segundos
