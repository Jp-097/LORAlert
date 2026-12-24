# Alerta LoRa · firmware ESP32-S3 + SX1262

Cada nodo usa el mismo firmware y puede transmitir y recibir directamente a 915 MHz. BLE Nordic UART enlaza un teléfono por nodo. La radio utiliza LoRa punto a punto de un salto, sin gateway, Wi-Fi, ESP-NOW, LoRaWAN ni repetidores. Cada ESP32 usa como ID los 12 dígitos hexadecimales de su identificador eFuse. El nombre es descriptivo y se guarda en NVS, en cfg/name.

## Cableado propuesto

Para el [ESP32-S3-DevKitM-1](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitm-1/user_guide.html) del proyecto con un módulo **SPI** SX1262 de 915 MHz. Los números son GPIO.

| SX1262 | ESP32-S3 |
|---|---|
| SCK | 12 |
| MISO | 13 |
| MOSI | 11 |
| NSS / CS | 10 |
| DIO1 / IRQ | 4 |
| NRESET | 5 |
| BUSY | 6 |
| GND | GND |
| VCC | Según la ficha del módulo. Diseño previsto para módulo de 3.3 V |

Confirma antes de energizar el modelo exacto, su alimentación, la antena para 915 MHz, el oscilador y el conmutador de RF. En [RadioConfig.h](include/RadioConfig.h) se asume TCXO de 1.8 V controlado por DIO3 y conmutación RF mediante DIO2. Cambia TcxoVolts a 0 para cristal. Si la placa usa TXEN/RXEN externos o un controlador UART, este cableado y binario no son directamente aplicables. Parámetros comunes a todos los nodos: 915 MHz, BW 125 kHz, SF9, CR 4/7, preámbulo de 8 símbolos, sincronización privada de RadioLib, CRC y 14 dBm. Revisa las condiciones de uso de radio aplicables antes de transmitir.

## Compilación

PlatformIO Core con espressif32 9.0.0, Arduino ESP32 4.0.0 y [RadioLib 7.4.0](https://github.com/jgromes/RadioLib/tree/7.4.0). Ejecuta desde esta carpeta.

```sh
pio run
pio run -t upload
```

Conecta solo la placa que quieras programar. El monitor de diagnóstico funciona a 115200. Si falla el SX1262, la app muestra la falla por BLE y bloquea el envío. Un nombre válido guardado en la versión anterior se conserva si se mantiene NVS. Elige un nombre de hasta 24 bytes al configurar un nodo nuevo. El anuncio BLE toma el nombre guardado en la siguiente desconexión o reinicio.

## Protocolo v1

NUS usa el servicio 6E400001-B5A3-F393-E0A9-E50E24DCCA9E con RX 0002 para escritura con respuesta y TX 0003 para notificación. En cada sentido, fragmenta las tramas UTF-8 en segmentos de hasta 19 bytes más una cabecera de un byte. Los 7 bits inferiores contienen el índice desde 0, el bit superior marca el último fragmento. El índice 0 reinicia la lectura. La trama completa admite hasta 240 bytes. LoRa transporta la trama completa en un solo paquete sin esa cabecera BLE.

| Enlace | Trama |
|---|---|
| App → nodo, al suscribirse | `Q1` |
| App → nodo, primer nombre | `N1\|nombre` |
| Nodo → app | `I1\|ID\|radioLista\|nombre` |
| Presencia por radio y BLE | `H1\|ID\|nombre` |
| App → nodo | `S1\|destino\|folio\|HH:mm\|zona\|alias\|texto` |
| Radio → nodo → app de destino | `L1\|origen\|destino\|folio\|HH:mm\|zona\|nodoOrigen\|alias\|texto` |
| Transmisión local o error | `T1\|folio` o `E1\|motivo` |

El firmware inserta su propio ID y nombre. El alias y el nombre admiten hasta 24 bytes UTF-8 cada uno, sin barras verticales. El texto permite barras verticales y hasta 140 bytes en una línea. Los códigos de zona son C, NO, NE, SO y SE. El folio consta de 8 dígitos hexadecimales. Se conservan 64 pares recientes de origen y folio para descartar duplicados.

Se anuncia presencia con un intervalo aleatorio de 60 a 90 segundos y se recuerdan hasta 20 vecinos. Al conectar se comunican los vistos en los últimos cinco minutos. Sin teléfono se conservan en RAM las 12 últimas tramas dirigidas al nodo. Se entregan a la cola de notificaciones al recibir Q1 y se pierden al reiniciar o si se interrumpe la transferencia. No hay reintentos, persistencia en disco ni acuse del destino. Los radios pueden perder mensajes cuando transmiten al mismo tiempo.

**Privacidad.** El filtro controla qué muestra cada nodo. El contenido, el alias, la zona, la hora, el nombre y los identificadores viajan sin cifrado ni autenticación. Otro receptor de radio puede leerlos o suplantarlos. No uses información sensible ni dependas de este prototipo como único canal de emergencia.

## Pruebas sin placa

```sh
c++ -std=c++17 -Iinclude test/protocol_test.cpp -o protocol_test
./protocol_test
c++ -std=c++17 -Iinclude -Itest/host src/core/MessageBus.cpp test/host/router_test.cpp -o router_test
./router_test
```

Las pruebas simulan el enlace, la recepción, los errores de radio, la configuración, la respuesta y la cola sin teléfono. Falta validar físicamente BLE y la radio.
