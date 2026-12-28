# Sistema de Monitoreo Ambiental con SRAM 6116 y Pantalla Nextion

Sistema embebido desarrollado en **Arduino Uno** para la adquisición, almacenamiento circular en memoria estática externa y visualización gráfica de variables ambientales (**temperatura, humedad y luminosidad**) en una pantalla táctil **Nextion**.

<div align="center">

![Sistema completo en operación](images/sistema_completo.jpeg)
*Montaje completo del sistema de monitoreo ambiental junto a la interfaz HMI Nextion.*

</div>

## 📋 Arquitectura y Funcionamiento

El sistema opera bajo dos modos seleccionados mediante un **interruptor físico** conectado al pin `A1` (`INPUT_PULLUP`):

1. **Modo Sensores (`SWITCH_PIN == HIGH`):**
   * Adquiere temperatura y humedad desde el sensor **DHT11** (cada `2.5 s`) e intensidad lumínica desde el **GY-30 / BH1750** vía I2C (cada `200 ms`).
   * Almacena continuamente los registros en la memoria SRAM externa cada `100 ms` (10 Hz) y actualiza los indicadores numéricos y gráficos de tendencia en la pantalla Nextion cada `500 ms`.
2. **Modo Memoria (`SWITCH_PIN == LOW`):**
   * Lee de forma secuencial y circular los datos previamente guardados en la SRAM (`READ_INTERVAL = 200 ms`) y los reproduce en los gráficos de la pantalla Nextion.

<div align="center">

![Interruptor selector de modo](images/switch_modo.jpeg)
*Interruptor físico de palanca conectado a `A1` para alternar entre Tiempo Real y lectura de SRAM.*

</div>

### Estructura de Datos en Memoria SRAM (`HY6116ALP-10`)
Cada medición se empaqueta en un registro de **4 bytes** (`struct Measurement`) almacenado consecutivamente en la memoria de 2 KiB (capacidad para 512 registros completos antes de dar la vuelta circular):
* **Byte 0:** Temperatura (`1 byte`, °C)
* **Byte 1:** Humedad relativa (`1 byte`, %)
* **Bytes 2–3:** Luminosidad en lux (`uint16_t` dividido en `lowByte` y `highByte`)

## 🛠️ Hardware y Circuitos Integrados

* **Microcontrolador:** Arduino Uno R3.
* **Memoria SRAM:** `HY6116ALP-10` (2K × 8 bits, encapsulado DIP-24).
* **Direccionamiento:** **3 contadores binarios síncronos `SN74LS163AN`** conectados en cascada para generar automáticamente las 11 líneas de dirección (`A0`–`A10`) mediante pulsos de reloj desde Arduino.
* **Sensores:** Módulo `DHT11` (temperatura/humedad) y módulo `GY-30` con chip `BH1750` (luminosidad I2C).
* **Pantalla HMI:** Nextion `NX4827P043-011R` (4.3", 480 × 272 px) comunicada mediante `SoftwareSerial` a `9600 baudios`.

<div align="center">

![SRAM HY6116 y contadores SN74LS163AN](images/sram_y_contadores.jpeg)
*Detalle de la memoria SRAM HY6116ALP-10 y los contadores binarios SN74LS163AN en el protoboard.*

![Sensores GY-30 y DHT11](images/sensores_dht11_gy30.jpeg)
*Módulos sensores GY-30 (I2C) y DHT11 junto al interruptor selector de modo.*

</div>

## 🔌 Diagrama y Tabla de Conexiones

### 1. Conexiones hacia Arduino Uno

| Pin Arduino | Etiqueta en Código | Módulo / Pin Destino | Función en el Sistema |
| :--- | :--- | :--- | :--- |
| `D2` – `D9` | `DATA_PINS[8]` | SRAM `HY6116` (`I/O0`–`I/O7`, pines 9–11 y 13–17) | Bus de datos bidireccional de 8 bits |
| `D10` | `CLOCK_PIN` | Contadores `SN74LS163AN` (`CLK`, pin 2) | Pulso de reloj común para avanzar dirección |
| `D11` | `RESET_PIN` | Contadores `SN74LS163AN` ($\overline{\text{CLR}}$, pin 1) | Reinicio síncrono del contador (activo en bajo) |
| `D12` | `WE_PIN` | SRAM `HY6116` ($\overline{\text{WE}}$, pin 21) | Habilitación de escritura (activo en bajo) |
| `D13` | `OE_PIN` | SRAM `HY6116` ($\overline{\text{OE}}$, pin 20) | Habilitación de salida/lectura (activo en bajo) |
| `A0` | `DHTPIN` | Sensor `DHT11` (`DATA`) | Lectura digital de temperatura y humedad |
| `A1` | `SWITCH_PIN` | Interruptor de palanca (a `GND`) | Selector Tiempo Real (`HIGH`) / Memoria (`LOW`) |
| `A2` / `A3` | `nextion(RX, TX)` | Pantalla Nextion (`TX` / `RX`) | Comunicación serial TTL a 9600 bps |
| `A4` / `A5` | `SDA` / `SCL` | Sensor `GY-30` (`SDA` / `SCL`) | Bus I2C para lectura de luminosidad |
| `5V` / `GND` | Alimentación | Protoboard (Bus común) | Alimentación regulada de lógica y sensores |

### 2. Interconexión Lógica (Contadores `SN74LS163AN` $\rightarrow$ SRAM `HY6116`)

* **Cascada de 12 bits:** Los tres contadores de 4 bits comparten las líneas `CLK` (`D10`) y $\overline{\text{CLR}}$ (`D11`). La salida de acarreo `RCO` (pin 15) del Contador 1 habilita las entradas `ENT`/`ENP` (pines 10 y 7) del Contador 2, y el `RCO` del Contador 2 habilita al Contador 3.
* **Bus de Direcciones (`A0`–`A10`):**
  * **Contador 1 (`QA`–`QD`, pines 14–11):** Conectados a los bits bajos `A0`–`A3` de la SRAM (pines 8, 7, 6, 5).
  * **Contador 2 (`QA`–`QD`, pines 14–11):** Conectados a los bits medios `A4`–`A7` de la SRAM (pines 4, 3, 2, 1).
  * **Contador 3 (`QA`–`QC`, pines 14–12):** Conectados a los bits altos `A8`–`A10` de la SRAM (pines 23, 22, 19).
* **Habilitación del chip:** El pin $\overline{\text{CS}}$ (pin 18) de la SRAM `HY6116` permanece conectado a `GND` para mantener el integrado habilitado permanentemente.

## 💻 Funcionamiento del Código (`monitoreo_ambiental_sram.ino`)

El firmware está diseñado mediante temporización no bloqueante (`millis()`) para coordinar sensores, memoria y pantalla de forma concurrente:

* **Control del Bus Bidireccional (`writeSRAM` / `readSRAM`):** Alterna dinámicamente la configuración de los pines `D2`–`D9` entre salida (`dataBusOutput`) e entrada (`dataBusInput`) respetando los tiempos de habilitación de las señales $\overline{\text{WE}}$ y $\overline{\text{OE}}$ de la SRAM.
* **Direccionamiento por Hardware (`clockCounter` / `resetCounter`):** Reinicia los contadores `SN74LS163AN` al inicio (`setup`) y envía un pulso de reloj en `D10` tras cada byte escrito o leído, avanzando automáticamente por las 2048 posiciones de memoria.
* **Empaquetado de Registros (`writeRecord` / `readRecord`):** Divide la variable `lux` de 16 bits en dos bytes (`lowByte` y `highByte`) para almacenar cada muestra completa en 4 direcciones consecutivas.
* **Comunicación y Escalado HMI (`updateDisplay` / `scaleGraph`):** Actualiza los cuadros de texto (`t0`, `t1`, `t2`) y envía puntos escalados (`0–59 px`) a los canales de onda (`ID 4`: temperatura `0–50 °C`, `ID 5`: humedad `0–100 %`, `ID 6`: luz `0–2000 lux`) mediante tramas finalizadas en `0xFF 0xFF 0xFF`.

## 🎥 Demostración en Video

En el siguiente video se observa el funcionamiento del sistema en tiempo real, el graficado en la pantalla Nextion y la conmutación hacia el modo de lectura desde la memoria SRAM mediante el interruptor:

<div align="center">

<!-- ARRASTRA TU VIDEO demo_monitoreo_ambiental.mp4 AQUÍ AL EDITAR EN LA WEB DE GITHUB Y BORRA ESTA LÍNEA -->

</div>

## 📚 Bibliotecas Requeridas

* `DHT sensor library` (Adafruit)
* `BH1750` (Christopher Laws)
* `Wire` y `SoftwareSerial` (incluidas en Arduino IDE)
