# Sistema de Monitoreo Ambiental con SRAM 6116 y Pantalla Nextion

Sistema embebido desarrollado en **Arduino Uno** para la adquisición, almacenamiento circular en memoria estática externa y visualización gráfica de variables ambientales (**temperatura, humedad y luminosidad**) en una pantalla táctil **Nextion**.

<div align="center">

![Sistema completo en operación](images/sistema_completo.png)
*Montaje completo del sistema de monitoreo ambiental junto a la interfaz HMI Nextion.*

</div>

## 📋 Arquitectura y Funcionamiento

El sistema opera bajo dos modos seleccionados mediante un **interruptor físico** conectado al pin `A1` (`INPUT_PULLUP`) [0.1.60]:

1. **Modo Sensores (`SWITCH_PIN == HIGH`):**
   * Adquiere temperatura y humedad desde el sensor **DHT11** (cada `2.5 s`) e intensidad lumínica desde el **GY-30 / BH1750** vía I2C (cada `200 ms`) [0.1.60].
   * Almacena continuamente los registros en la memoria SRAM externa cada `100 ms` (10 Hz) y actualiza los indicadores numéricos y gráficos de tendencia en la pantalla Nextion cada `500 ms` [0.1.60].
2. **Modo Memoria (`SWITCH_PIN == LOW`):**
   * Lee de forma secuencial y circular los datos previamente guardados en la SRAM (`READ_INTERVAL = 200 ms`) y los reproduce en los gráficos de la pantalla Nextion [0.1.60].

### Estructura de Datos en Memoria SRAM (`HY6116ALP-10`)
Cada medición se empaqueta en un registro de **4 bytes** (`struct Measurement`) almacenado consecutivamente en la memoria de 2 KiB (capacidad para 512 registros completos antes de dar la vuelta circular) [0.1.60]:
* **Byte 0:** Temperatura (`1 byte`, °C) [0.1.60]
* **Byte 1:** Humedad relativa (`1 byte`, %) [0.1.60]
* **Bytes 2–3:** Luminosidad en lux (`uint16_t` dividido en `lowByte` y `highByte`) [0.1.60]

## 🛠️ Hardware y Circuitos Integrados

* **Microcontrolador:** Arduino Uno R3.
* **Memoria SRAM:** `HY6116ALP-10` (2K × 8 bits, encapsulado DIP-24).
* **Direccionamiento:** **3 contadores binarios síncronos `SN74LS163AN`** conectados en cascada para generar automáticamente las 11 líneas de dirección (`A0`–`A10`) mediante pulsos de reloj desde Arduino [0.1.60].
* **Sensores:** Módulo `DHT11` (temperatura/humedad) y módulo `GY-30` con chip `BH1750` (luminosidad I2C) [0.1.60].
* **Pantalla HMI:** Nextion `NX4827P043-011R` (4.3", 480 × 272 px) comunicada mediante `SoftwareSerial` a `9600 baudios` [0.1.60].

<div align="center">

![SRAM HY6116 y contadores SN74LS163AN](images/sram_y_contadores.png)
*Detalle de la memoria SRAM HY6116ALP-10 y los contadores binarios SN74LS163AN en el protoboard.*

![Sensores GY-30 y DHT11](images/sensores_dht11_gy30.png)
*Módulos sensores GY-30 (I2C) y DHT11 junto al interruptor selector de modo.*

</div>

## 🔌 Mapa de Conexiones (Arduino Uno)

| Pin Arduino | Función / Señal | Componente Destino |
| :--- | :--- | :--- |
| `D2` – `D9` | Bus de datos bidireccional (`I/O0`–`I/O7`) | Memoria SRAM `HY6116` [0.1.60] |
| `D10` | `CLOCK_PIN` (Incremento de dirección) | Contadores `SN74LS163AN` [0.1.60] |
| `D11` | `RESET_PIN` (Reinicio de contador, activo en bajo) | Contadores `SN74LS163AN` [0.1.60] |
| `D12` | `WE_PIN` (Write Enable, activo en bajo) | SRAM `HY6116` (Pin 21) [0.1.60] |
| `D13` | `OE_PIN` (Output Enable, activo en bajo) | SRAM `HY6116` (Pin 20) [0.1.60] |
| `A0` | Señal digital de datos | Sensor `DHT11` [0.1.60] |
| `A1` | `SWITCH_PIN` (Selector Tiempo Real / Memoria) | Interruptor de palanca (`INPUT_PULLUP`) [0.1.60] |
| `A2` / `A3` | `RX` / `TX` (`SoftwareSerial` 9600 bps) | Pantalla Nextion [0.1.60] |
| `A4` / `A5` | `SDA` / `SCL` (Bus I2C) | Sensor de luz `GY-30` (`BH1750`) [0.1.60] |

## 🎥 Demostración en Video

En el siguiente video se observa el funcionamiento del sistema en tiempo real, el graficado en la pantalla Nextion y la conmutación hacia el modo de lectura desde la memoria SRAM mediante el interruptor:

<div align="center">

<!-- ARRASTRA TU VIDEO .mp4 AQUÍ AL EDITAR EN LA WEB DE GITHUB Y BORRA ESTA LÍNEA -->

</div>

## 📚 Bibliotecas Requeridas

* `DHT sensor library` (Adafruit) [0.1.60]
* `BH1750` (Christopher Laws) [0.1.60]
* `Wire` y `SoftwareSerial` (incluidas en Arduino IDE) [0.1.60]

