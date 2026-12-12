
# ESP32 Bullet Sensor Water Level Monitor

A water tank level monitor built around an **ESP32 DevKit V1**. Four bullet-type level sensors measure the water level, a **1.3" OLED** shows it locally, and a **LoRa (SX1278, 433 MHz)** module transmits it wirelessly. The board is powered from 12 V through a buck converter.

**Status:** breadboard prototype working. The custom PCB design files are included in `hardware/`; PCB testing is in progress.

## Photos

**OLED output from the running firmware** (level %, LoRa status, packet counter and the four sensor boxes):

![OLED display output](image/oled-display-output.jpg)

**Breadboard prototype** (ESP32, OLED, LoRa, buck converter, pull-down resistors and the bullet sensors):

![Breadboard prototype](image/breadboard-prototype.jpg)

## PCB layout

Custom PCB layout designed in KiCad: ESP32 DevKit V1, LoRa module, HW-688 buck converter, pull-down resistors and sensor connectors.

![PCB layout](image/pcb-layout.png)

## How it works

- 5 bullet sensors are used: **4 level sensors** and **1 ground sensor**.
- The 4 level sensor signal lines go to ESP32 GPIO pins, each with a **100k pull-down resistor** to GND, so a dry sensor reads LOW.
- The 5th sensor is connected to GND (common reference), so it needs no GPIO pin and no resistor. This is why there are 4 resistors for 5 sensors.
- The ESP32 reads the 4 sensors, calculates the level (0, 25, 50, 75 or 100 %), shows it on the OLED and sends it over LoRa every 2 seconds.
- Each sensor is read 5 times and the majority is used, to remove noise from water ripples.

LoRa packet format:

```
WL,<sensors wet>,<S1 S2 S3 S4>
Example: WL,3,1110   (3 sensors wet; S1, S2, S3 wet and S4 dry)
```

## Components

| Part | Details |
|---|---|
| Microcontroller | ESP32 DevKit V1 (30-pin) |
| Level sensors | 5 bullet sensors (4 level + 1 ground) |
| Pull-down resistors | 4 x 100k |
| Display | 1.3" I2C OLED (SH1106), address 0x3C |
| Radio | LoRa Ra-02 (SX1278), 433 MHz |
| Power | 12 V input, HW-688 buck converter to 5 V |

## Pin connections

**Bullet sensors**

| Sensor | ESP32 pin |
|---|---|
| Sensor 1 (lowest) | D25 |
| Sensor 2 | D33 |
| Sensor 3 | D34 (input only) |
| Sensor 4 (highest) | D32 |
| Sensor 5 (ground sensor) | GND |

**LoRa Ra-02**

| LoRa pin | ESP32 pin |
|---|---|
| GND | GND |
| 3V3 | 3V3 |
| RST | D14 |
| DIO0 | D26 |
| NSS | D5 |
| MOSI | D23 |
| MISO | D19 |
| SCK | D18 |

**OLED (I2C)**

| OLED pin | ESP32 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCK (SCL) | D22 |
| SDA | D21 |

**Buck converter (HW-688)**

| Buck pin | Connected to |
|---|---|
| 5V | ESP32 5V / VIN |
| GND | GND |

## Repository structure

```
firmware/bullet_sensor_tx/bullet_sensor_tx.ino   Arduino sketch (transmitter)
hardware/Schematic/                              Schematic PDF
hardware/Kicad-Project/                          KiCad schematic, PCB and custom footprints
hardware/Gerber file/                            Gerber files (zip)
image/                                           Photos
```

## Schematic

[Open the schematic PDF](hardware/Schematic/bullet%20sensor%20connections.pdf)

## Build and flash

1. Install the **Arduino IDE** and add ESP32 board support.
2. Install these libraries from the Library Manager:
   - `LoRa` by Sandeep Mistry
   - `Adafruit GFX Library`
   - `Adafruit SH110X`
3. Open `firmware/bullet_sensor_tx/bullet_sensor_tx.ino`.
4. Select the board **ESP32 Dev Module** and the correct COM port.
5. Upload the sketch.

Settings you may need to change in the code:

- `SENSOR_ACTIVE_STATE`: set to `LOW` if your sensors read the opposite way (wet = LOW).
- `SENSOR_PINS`: reorder the pins if your sensors are wired in a different order from lowest to highest.
- `LORA_SYNC` and `LORA_FREQ`: must match the receiver.

## Hardware files

- The KiCad project is in `hardware/Kicad-Project/`. Open `bullet sensor connections.kicad_pro` in KiCad.
- The custom footprints (`.pretty` folders) are included, so the project opens without missing libraries. If KiCad cannot find them, check the paths in `fp-lib-table` and `sym-lib-table`.
- The Gerber files are in `hardware/Gerber file/`.

## Author

Sharanakumar Gadag, Electronics and Communication Engineering.
