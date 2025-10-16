// Ejemplo de implementación del cliente iOS para recibir archivos CSV vía BLE
// Este código muestra cómo implementar el protocolo de transferencia

import CoreBluetooth
import Foundation

class BLEFileTransferManager: NSObject {
    
    // UUIDs del servicio (deben coincidir con ESP32)
    private let serviceUUID = CBUUID(string: "6E400001-B5A3-F393-E0A9-E50E24DCCA9E")
    private let rxCharUUID = CBUUID(string: "6E400002-B5A3-F393-E0A9-E50E24DCCA9E") // Write
    private let txCharUUID = CBUUID(string: "6E400003-B5A3-F393-E0A9-E50E24DCCA9E") // Notify
    
    private var centralManager: CBCentralManager!
    private var peripheral: CBPeripheral?
    private var rxCharacteristic: CBCharacteristic?
    private var txCharacteristic: CBCharacteristic?
    
    // Variables para transferencia de archivos
    private var receivedData = Data()
    private var expectedFileSize: Int = 0
    private var currentFileName: String = ""
    private var isReceivingFile = false
    private var receiveBuffer = ""
    
    // Callbacks
    var onFileListReceived: (([FileInfo]) -> Void)?
    var onFileReceived: ((String, Data) -> Void)?
    var onProgress: ((Float) -> Void)?
    var onError: ((String) -> Void)?
    
    struct FileInfo {
        let name: String
        let size: Int
    }
    
    override init() {
        super.init()
        centralManager = CBCentralManager(delegate: self, queue: nil)
    }
    
    // MARK: - Comandos
    
    func requestFileList() {
        sendCommand("READ_SD")
    }
    
    func requestFile(filename: String) {
        sendCommand("TRANSFER_FILE:\(filename)")
    }
    
    func sendPing() {
        sendCommand("PING")
    }
    
    private func sendCommand(_ command: String) {
        guard let rxChar = rxCharacteristic,
              let peripheral = peripheral else {
            print("❌ No hay conexión establecida")
            return
        }
        
        let commandWithNewline = command + "\n"
        if let data = commandWithNewline.data(using: .utf8) {
            peripheral.writeValue(data, for: rxChar, type: .withResponse)
            print("📤 Comando enviado: \(command)")
        }
    }
    
    // MARK: - Procesamiento de Datos Recibidos
    
    private func processReceivedData(_ data: Data) {
        // Convertir a string para procesar comandos
        if let text = String(data: data, encoding: .utf8) {
            receiveBuffer += text
            
            // Procesar líneas completas
            while let range = receiveBuffer.range(of: "\n") {
                let line = String(receiveBuffer[..<range.lowerBound])
                receiveBuffer.removeSubrange(...range.lowerBound)
                
                processLine(line.trimmingCharacters(in: .whitespacesAndNewlines))
            }
        } else if isReceivingFile {
            // Si estamos recibiendo un archivo, son datos binarios
            receivedData.append(data)
            
            // Calcular progreso
            if expectedFileSize > 0 {
                let progress = Float(receivedData.count) / Float(expectedFileSize)
                onProgress?(progress)
                print("📥 Progreso: \(Int(progress * 100))% (\(receivedData.count)/\(expectedFileSize) bytes)")
            }
        }
    }
    
    private func processLine(_ line: String) {
        print("📨 Línea recibida: \(line)")
        
        // Procesar lista de archivos
        if line.hasPrefix("FILE:") {
            let parts = line.dropFirst(5).split(separator: ",")
            if parts.count == 2,
               let size = Int(parts[1]) {
                let filename = String(parts[0])
                // Aquí puedes acumular la lista de archivos
                print("📄 Archivo: \(filename) - \(size) bytes")
            }
        }
        else if line == "END_FILE_LIST" {
            print("✅ Lista de archivos completada")
            // Aquí puedes notificar que la lista está completa
        }
        // Inicio de transferencia de archivo
        else if line.hasPrefix("FILE_START:") {
            let parts = line.dropFirst(11).split(separator: ",")
            if parts.count == 2,
               let size = Int(parts[1]) {
                currentFileName = String(parts[0])
                expectedFileSize = size
                receivedData = Data()
                isReceivingFile = true
                print("🚀 Iniciando recepción de \(currentFileName) - \(size) bytes")
            }
        }
        // Fin de transferencia de archivo
        else if line.hasPrefix("FILE_END:") {
            let parts = line.dropFirst(9).split(separator: ",")
            if parts.count == 2,
               let receivedSize = Int(parts[1]) {
                let filename = String(parts[0])
                
                print("✅ Archivo recibido: \(filename)")
                print("   Bytes esperados: \(expectedFileSize)")
                print("   Bytes recibidos: \(receivedData.count)")
                
                // Validar tamaño
                if receivedData.count == expectedFileSize {
                    print("✅ Transferencia exitosa")
                    onFileReceived?(filename, receivedData)
                    
                    // Guardar archivo (ejemplo)
                    saveFile(filename: filename, data: receivedData)
                } else {
                    print("❌ Error: tamaño no coincide")
                    onError?("Tamaño de archivo no coincide")
                }
                
                // Reset estado
                isReceivingFile = false
                receivedData = Data()
                expectedFileSize = 0
                currentFileName = ""
            }
        }
        // Errores
        else if line.hasPrefix("ERROR:") {
            let error = String(line.dropFirst(6))
            print("❌ Error: \(error)")
            onError?(error)
        }
        // Respuesta PONG
        else if line == "PONG" {
            print("🏓 PONG recibido")
        }
        // Otras respuestas
        else {
            print("ℹ️ Respuesta: \(line)")
        }
    }
    
    private func saveFile(filename: String, data: Data) {
        // Guardar en directorio de documentos
        let documentsPath = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
        let fileURL = documentsPath.appendingPathComponent(filename)
        
        do {
            try data.write(to: fileURL)
            print("💾 Archivo guardado en: \(fileURL.path)")
            
            // Convertir CSV a String para verificar
            if let csvString = String(data: data, encoding: .utf8) {
                let lines = csvString.split(separator: "\n")
                print("📊 CSV tiene \(lines.count) líneas")
                if lines.count > 0 {
                    print("   Primera línea: \(lines[0])")
                }
            }
        } catch {
            print("❌ Error al guardar archivo: \(error)")
        }
    }
}

// MARK: - CBCentralManagerDelegate

extension BLEFileTransferManager: CBCentralManagerDelegate {
    func centralManagerDidUpdateState(_ central: CBCentralManager) {
        switch central.state {
        case .poweredOn:
            print("✅ Bluetooth encendido")
            centralManager.scanForPeripherals(withServices: [serviceUUID], options: nil)
        case .poweredOff:
            print("❌ Bluetooth apagado")
        case .unsupported:
            print("❌ Bluetooth no soportado")
        default:
            print("⚠️ Estado desconocido")
        }
    }
    
    func centralManager(_ central: CBCentralManager, didDiscover peripheral: CBPeripheral, 
                       advertisementData: [String : Any], rssi RSSI: NSNumber) {
        print("🔍 Dispositivo encontrado: \(peripheral.name ?? "Sin nombre")")
        
        if peripheral.name == "SprinterONE" {
            self.peripheral = peripheral
            centralManager.stopScan()
            centralManager.connect(peripheral, options: nil)
        }
    }
    
    func centralManager(_ central: CBCentralManager, didConnect peripheral: CBPeripheral) {
        print("✅ Conectado a: \(peripheral.name ?? "Sin nombre")")
        peripheral.delegate = self
        peripheral.discoverServices([serviceUUID])
    }
    
    func centralManager(_ central: CBCentralManager, didDisconnectPeripheral peripheral: CBPeripheral, error: Error?) {
        print("❌ Desconectado")
        isReceivingFile = false
    }
}

// MARK: - CBPeripheralDelegate

extension BLEFileTransferManager: CBPeripheralDelegate {
    func peripheral(_ peripheral: CBPeripheral, didDiscoverServices error: Error?) {
        guard let services = peripheral.services else { return }
        
        for service in services {
            if service.uuid == serviceUUID {
                peripheral.discoverCharacteristics([rxCharUUID, txCharUUID], for: service)
            }
        }
    }
    
    func peripheral(_ peripheral: CBPeripheral, didDiscoverCharacteristicsFor service: CBService, error: Error?) {
        guard let characteristics = service.characteristics else { return }
        
        for characteristic in characteristics {
            if characteristic.uuid == rxCharUUID {
                rxCharacteristic = characteristic
                print("✅ RX Characteristic encontrada")
            }
            else if characteristic.uuid == txCharUUID {
                txCharacteristic = characteristic
                peripheral.setNotifyValue(true, for: characteristic)
                print("✅ TX Characteristic encontrada - Notificaciones activadas")
            }
        }
    }
    
    func peripheral(_ peripheral: CBPeripheral, didUpdateValueFor characteristic: CBCharacteristic, error: Error?) {
        guard let data = characteristic.value else { return }
        processReceivedData(data)
    }
}

// MARK: - Ejemplo de Uso

/*
 
// Crear instancia
let bleManager = BLEFileTransferManager()

// Configurar callbacks
bleManager.onFileReceived = { filename, data in
    print("Archivo recibido: \(filename) - \(data.count) bytes")
}

bleManager.onProgress = { progress in
    print("Progreso: \(Int(progress * 100))%")
}

bleManager.onError = { error in
    print("Error: \(error)")
}

// Solicitar lista de archivos
bleManager.requestFileList()

// Solicitar un archivo específico
bleManager.requestFile(filename: "SPRINT_20241016_143022.csv")

*/
