#!/usr/bin/env python3
"""
Cliente de prueba para BLE File Transfer
Simula un cliente que se conecta al ESP32 y descarga archivos CSV

Requisitos:
    pip install bleak asyncio

Uso:
    python test_client.py
"""

import asyncio
import sys
from bleak import BleakClient, BleakScanner
from datetime import datetime

# UUIDs del servicio (deben coincidir con ESP32)
SERVICE_UUID = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
RX_CHAR_UUID = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"  # Write
TX_CHAR_UUID = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"  # Notify

# Variables globales para recepción
received_buffer = ""
received_data = bytearray()
is_receiving_file = False
expected_file_size = 0
current_filename = ""

def notification_handler(sender, data):
    """Maneja las notificaciones BLE recibidas"""
    global received_buffer, received_data, is_receiving_file
    global expected_file_size, current_filename
    
    try:
        # Intentar decodificar como texto
        text = data.decode('utf-8')
        received_buffer += text
        
        # Procesar líneas completas
        while '\n' in received_buffer:
            line_end = received_buffer.index('\n')
            line = received_buffer[:line_end].strip()
            received_buffer = received_buffer[line_end + 1:]
            
            process_line(line)
    
    except UnicodeDecodeError:
        # Son datos binarios (parte del archivo)
        if is_receiving_file:
            received_data.extend(data)
            progress = len(received_data) / expected_file_size * 100 if expected_file_size > 0 else 0
            
            if len(received_data) % 5000 < 180:  # Log cada ~5KB
                print(f"📥 Progreso: {progress:.1f}% ({len(received_data)}/{expected_file_size} bytes)")

def process_line(line):
    """Procesa una línea de texto recibida"""
    global is_receiving_file, expected_file_size, current_filename, received_data
    
    print(f"📨 Recibido: {line}")
    
    if line.startswith("FILE:"):
        # Archivo en lista
        parts = line[5:].split(',')
        if len(parts) == 2:
            filename, size = parts[0], parts[1]
            print(f"   📄 {filename} - {size} bytes")
    
    elif line == "END_FILE_LIST":
        print("✅ Lista de archivos completada")
    
    elif line.startswith("FILE_START:"):
        # Inicio de transferencia
        parts = line[11:].split(',')
        if len(parts) == 2:
            current_filename = parts[0]
            expected_file_size = int(parts[1])
            received_data = bytearray()
            is_receiving_file = True
            print(f"🚀 Iniciando recepción: {current_filename} ({expected_file_size} bytes)")
    
    elif line.startswith("FILE_END:"):
        # Fin de transferencia
        parts = line[9:].split(',')
        if len(parts) == 2:
            filename = parts[0]
            size = int(parts[1])
            
            print(f"✅ Transferencia completada: {filename}")
            print(f"   Bytes esperados: {expected_file_size}")
            print(f"   Bytes recibidos: {len(received_data)}")
            
            # Validar tamaño
            if len(received_data) == expected_file_size:
                print("✅ Tamaño correcto")
                save_file(filename, received_data)
            else:
                print("❌ Error: tamaño no coincide")
            
            # Reset estado
            is_receiving_file = False
            received_data = bytearray()
            expected_file_size = 0
            current_filename = ""
    
    elif line.startswith("ERROR:"):
        error = line[6:]
        print(f"❌ Error: {error}")
    
    elif line == "PONG":
        print("🏓 PONG recibido")
    
    else:
        print(f"ℹ️  Respuesta: {line}")

def save_file(filename, data):
    """Guarda el archivo recibido"""
    try:
        with open(filename, 'wb') as f:
            f.write(data)
        print(f"💾 Archivo guardado: {filename}")
        
        # Mostrar primeras líneas del CSV
        try:
            csv_text = data.decode('utf-8')
            lines = csv_text.split('\n')
            print(f"📊 CSV tiene {len(lines)} líneas")
            if len(lines) > 0:
                print(f"   Header: {lines[0]}")
            if len(lines) > 1:
                print(f"   Primera línea: {lines[1]}")
        except:
            pass
    
    except Exception as e:
        print(f"❌ Error al guardar archivo: {e}")

async def send_command(client, command):
    """Envía un comando al ESP32"""
    print(f"📤 Enviando: {command}")
    command_with_newline = command + "\n"
    await client.write_gatt_char(RX_CHAR_UUID, command_with_newline.encode('utf-8'))
    await asyncio.sleep(0.1)  # Pequeño delay

async def main():
    print("🔍 Buscando SprinterONE...")
    
    # Buscar dispositivo
    devices = await BleakScanner.discover()
    target_device = None
    
    for device in devices:
        if device.name == "SprinterONE":
            target_device = device
            print(f"✅ Encontrado: {device.name} ({device.address})")
            break
    
    if not target_device:
        print("❌ No se encontró SprinterONE")
        print("\nDispositivos encontrados:")
        for device in devices:
            print(f"  - {device.name or 'Sin nombre'} ({device.address})")
        return
    
    # Conectar
    print(f"\n📡 Conectando a {target_device.name}...")
    
    async with BleakClient(target_device.address) as client:
        print(f"✅ Conectado")
        
        # Habilitar notificaciones
        await client.start_notify(TX_CHAR_UUID, notification_handler)
        print("✅ Notificaciones habilitadas")
        
        # Menú interactivo
        while True:
            print("\n" + "="*50)
            print("MENÚ DE COMANDOS:")
            print("="*50)
            print("1. PING - Test de conexión")
            print("2. INFO - Información del dispositivo")
            print("3. VERSION - Versión del firmware")
            print("4. READ_SD - Listar archivos")
            print("5. TRANSFER_FILE - Descargar archivo")
            print("6. Comando personalizado")
            print("0. Salir")
            print("="*50)
            
            choice = input("\nSelecciona opción: ").strip()
            
            if choice == "0":
                print("👋 Cerrando conexión...")
                break
            
            elif choice == "1":
                await send_command(client, "PING")
                await asyncio.sleep(1)
            
            elif choice == "2":
                await send_command(client, "INFO")
                await asyncio.sleep(1)
            
            elif choice == "3":
                await send_command(client, "VERSION")
                await asyncio.sleep(1)
            
            elif choice == "4":
                await send_command(client, "READ_SD")
                await asyncio.sleep(2)
            
            elif choice == "5":
                filename = input("Nombre del archivo: ").strip()
                if filename:
                    await send_command(client, f"TRANSFER_FILE:{filename}")
                    # Esperar a que termine la transferencia
                    await asyncio.sleep(0.5)
                    while is_receiving_file:
                        await asyncio.sleep(0.1)
                    await asyncio.sleep(1)
            
            elif choice == "6":
                command = input("Comando: ").strip()
                if command:
                    await send_command(client, command)
                    await asyncio.sleep(1)
            
            else:
                print("❌ Opción inválida")
        
        # Deshabilitar notificaciones
        await client.stop_notify(TX_CHAR_UUID)
        print("✅ Desconectado")

if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\n\n⚠️  Interrumpido por usuario")
        sys.exit(0)
    except Exception as e:
        print(f"\n❌ Error: {e}")
        sys.exit(1)
