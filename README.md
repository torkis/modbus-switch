# Modbus switch (8 channels)

An 8-channel Modbus RTU relay module for an RS485 bus, with an STM32F030 microcontroller. The modules are chained with standard network cable (RJ45) and controlled from Home Assistant through the [Modbus gateway](https://torkis.me/projects/modbus-gateway/).

📖 Project page: **https://torkis.me/projects/modbus-switch/** ([magyarul](https://torkis.me/hu/projects/modbus-switch/))

![PCB layout](docs/images/pcb-layout.png)

## Overview

- **8 relays** (Omron G5NB, 24 V coil) driven by a ULN2803, contacts on two 6-pin terminal blocks (SW1-4 + COM, SW5-8 + COM).
- **Modbus RTU slave** over RS485 (ADM485), 9600 8N1. Relays are coils 0-7 (coil 0 = K8); the slave address is stored in the microcontroller.
- **RJ45 IN and OUT** connectors: the bus (A, B) and the supply (VIN, GND) go through, so modules are simply chained with network cable.
- **Bias and termination** with jumpers (BIAS, TERM).
- **5 V link** jumpers: a module mounted next to another one can run without its own 5 V supply.
- In my house four of these modules switch the lighting (24 V LED). The [ESP switch](https://torkis.me/projects/espswitch/) was designed to replace them.

## Repository layout

| Path | Content |
|---|---|
| `docs/modbus-sw-schematic.pdf` | Schematic (2 sheets) + PCB print |
| `docs/bom.csv` | Bill of materials with notes |
| `docs/images/` | Schematic and PCB layout previews |
| `production/modbus-sw-gerber.zip` | Gerber and drill files |
| `firmware/` | STM32 firmware (C, LL drivers, FreeModbus) |

Ready-to-order files and the built firmware (`.hex`, `.bin`) are attached to every [release](https://github.com/torkis/modbus-switch/releases/latest).

## Power supply

- VIN comes from the RJ45 cable (pins 4, 5; GND on 7, 8): 24 V in my installation, the relay coils run from it. With 12 V use G5NB-1A-E-DC12 relays.
- U1 TPS54231 buck converter makes 5 V from VIN for the RS485 transceiver (input range 12-26 V as designed). D1 protects against reverse polarity.
- U2 LP5907 LDO makes VDD (3.3 V) for the microcontroller.

### 5 V link (SB4, SB5)

| Jumper | Diode | Function |
|---|---|---|
| SB4 (5V LINK VIN) | D3 | takes 5 V from the IN cable |
| SB5 (5V LINK VOUT) | D4 | gives this module's 5 V to the OUT cable |

With these, a module mounted right next to another one can be built without the buck converter (U1 and its parts): close SB5 on the module that has the supply and SB4 on the one without. Over a longer cable this does not work.

## RS485 bus

| RJ45 pin | Signal |
|---|---|
| 1 / 2 | A / B |
| 3 | 5 V link |
| 4, 5 | VIN |
| 7, 8 | GND |

- BIAS (SB1, SB2): 560 Ω bias resistors, close only on one device of the bus.
- TERM (SB3): 120 Ω termination, close on the two devices at the ends of the bus.

## Firmware

Plain C with the STM32 LL drivers and [FreeModbus](https://github.com/cwalter-at/freemodbus) (BSD). The microcontroller runs at 24 MHz from its internal oscillator. The pins and the optional features are set in `firmware/include/conf.h`.

### Modbus registers (9600 8N1)

| Type | Address | Function |
|---|---|---|
| Coil | 0-7 | Relays K8-K1: coil 0 = K8 (SW8), coil 7 = K1 (SW1) |
| Holding register | 0 | Slave address (1-247), stored in the option bytes |
| Input register | 0 | Chip temperature, 0.01 °C (rough, internal sensor) * |
| Input register | 1 | VDDA, mV * |
| Input register | 2 | DS18B20 on J3, 0.01 °C * |
| Input register | 3 | ADC on PA6, raw value (not connected on the v1.1 board) * |

\* Only with `ENABLE_MEASUREMENT`, which is off in the default build; without it these registers read 0.

Function codes: 1, 5, 15 (coils), 3, 6 (holding), 4 (input), 17 (report slave ID).

### Build and flash

```sh
cd firmware
make            # needs arm-none-eabi-gcc
make docker     # or build in a container, no local toolchain needed
make flash      # st-flash through an ST-Link on P1 (SWD)
make EXTRA_CFLAGS=-DENABLE_MEASUREMENT   # with the measurements
```

The project can also be imported into STM32CubeIDE.

### Setting the slave address

A new module answers on address **1**. To change it, write holding register 0 with the **current** address in the high byte and the **new** one in the low byte, so a module cannot be renumbered by mistake. Connect the modules one at a time. For example with [mbpoll](https://github.com/epsilonrt/mbpoll), from 1 to 100 (0x0164 = 356):

```sh
mbpoll -m rtu -b 9600 -P none -a 1 -t 4 -r 1 /dev/ttyUSB0 356   # address 1 → 100
```

The module switches to the new address right away (the reply to this write may time out) and keeps it after power-off.

### Home Assistant

Add the module to the [Modbus gateway](https://torkis.me/projects/modbus-gateway/) ESPHome configuration as a `modbus_controller` with its address, and its relays as `coil` switches 0-7.

## License

- Hardware (`docs/`, `production/`): [CERN-OHL-P-2.0](LICENSES/CERN-OHL-P-2.0.txt)
- Firmware (`firmware/src/`): [MIT](LICENSES/MIT.txt)
- Third-party code in `firmware/libs/` keeps its own license: FreeModbus (BSD-3-Clause, the port files from its LGPL-2.1 template), STM32 LL drivers and CMSIS (STMicroelectronics / Arm, BSD-3-Clause / Apache-2.0).
