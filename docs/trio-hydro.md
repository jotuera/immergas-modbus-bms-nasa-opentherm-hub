# TRIO HYDRO (Samsung outdoor unit + OpenTherm boiler) – testers wanted

**English** · [Polski](trio-hydro.pl.md)

Back to the [protocol overview](../README.md).

> **Planned – looking for testers.** The configuration is ready but not tested on a unit yet. This page collects what
> the Immergas manuals say about its buses and how the hub would connect. If you have a TRIO HYDRO (ELECTRIC or
> HYBRID 5 / 8 / 12) and would like to help, open an issue or write to me – we check and adjust the configuration
> together at the first installation.

The Immergas **TRIO HYDRO** is a monoblock heat pump system: the indoor unit (built-in or in a technical cabinet, 160 L
cylinder) with the **UE HYDRO HP 5 / 8 / 12** outdoor unit. The **HYBRID** version adds a **VICTRIX TERA 24 PLUS**
gas boiler that the indoor unit drives over OpenTherm. So it is another hub – the same packages, a different set of
buses than the MAGIS PRO / COMBO V2.

## Buses

From the Immergas manuals *TRIO HYDRO 5-8-12*, *TRIO HYDRO sistema HYBRID 5-8-12* and *UE HYDRO HP 5-8-12*:

| Link | Protocol | What the manuals show | Hub |
|---|---|---|---|
| Outdoor unit UE HYDRO HP ↔ outdoor-unit interface board (A22) | **Samsung NASA, F1 / F2** | terminals F1 / F2, keys K1–K4 with a 7-segment display (Tx / Rx), errors 101 / 201 / 202 / 203 – a Samsung EHS monoblock | `f1f2_` packages, listen first (as on the MAGIS PRO / COMBO V2) |
| Indoor unit ↔ boiler (HYBRID only) | **OpenTherm**, boiler terminals 41 – 44 | "Comunicazione OT con caldaia"; on a HYBRID 8 the controller talks to an **IU23** converter over D+ / D- (slave 21), and the IU23 to the boiler (issue #11) | `ot_` packages as a **gateway**: the indoor unit stays the master, the hub sits in between |
| Indoor unit ↔ zone devices (zone panel, T / H sensor, Dominus V2) – **D+ / D- / GND, X102** | **Modbus RTU, 9600 8E1**, indoor unit = master | zone panel address **41** (zone 1) / **42** (zone 2), T / H sensors 131 / 132 | hypothesis: the same zone panel protocol (0x29) the hub emulates on the MAGIS D+ / D- (`dd_` packages) |
| Indoor unit ↔ A26 remote panel – **T+ / T-, X105** (+Vdc / GND supply the A26) | **Modbus RTU, 19200 8E1**, **A26 = master**, indoor unit = slave 21 (issues #8, #10) | the indoor board reports itself as a MAGIS PRO V2 (*Modello PdC* = Pro 9 V2, software 8.11), where T- / T+ is the BMS port (9600 8N2) | **listen only** (`zone_listen`), no `tt_` master next to it; experimental [gateway in series](#a26-gateway) (1.19.0); [register map](trio-hydro-register-map.md) |
| Interface board A22 ↔ main board | Modbus RS485, internal | error 111 "Errore di comunicazione MODBUS" | not used |

The indoor unit also has the parameter *Definizione impianto → Supervisione impianto = NO / Domin / BMS*. The manuals
give no register map or terminals for the BMS option, so it stays open.

## Hardware (planned)

**HYBRID** – one AtomS3 Lite with an ATOMIC PortABC: the OpenTherm gateway between the indoor unit and the boiler and
**two RS485 buses** – Samsung F1/F2 and the zone bus. That takes all 8 free GPIOs (2 OpenTherm shields × 2 signals +
2 RS485 × 2), so the 3.3 V for the shields comes from a small regulator, not from a GPIO.

| Part | Where |
|---|---|
| [M5Stack AtomS3 Lite](https://docs.m5stack.com/en/core/AtomS3%20Lite) + USB-C 5 V power supply | – |
| [M5Stack ATOMIC PortABC](https://botland.com.pl/seria-atom/23346-m5stack-atomic-portabc-extension-base-modul-rozszerzen-unit-do-modulow-deweloperskich-m5atom-m5stack-a130-6972934174567.html) | under the AtomS3 Lite |
| Grove cable + [Grove → 4-pin screw terminal](https://botland.com.pl/grove-konwertery-i-przetworniki/11348-grove-4-pinowe-zlacze-srubowe-5904422340063.html) | **port A** – the junction: GND and 5 V go both to the Master shield and to the regulator |
| [DIYLess Master OpenTherm Shield](https://diyless.com/product/master-opentherm-shield) | port A (G39 → D2, G38 → D1, GND) → boiler VICTRIX TERA, terminals 41 / 44 |
| 3.3 V regulator module: any AMS1117-3.3 module or the ready-made [Pololu D24V5F3, step-down 3.3 V 0.5 A](https://botland.com.pl/przetwornice-step-down/3109-d24v5f3-przetwornica-step-down-33v-05a-pololu-2842-5904422360115.html) (VIN / GND / VOUT) | IN ← 5 V of port A, GND common, **OUT → 3V3 of both shields** |
| [DIYLess Slave OpenTherm Shield](https://diyless.com/product/slave-opentherm-shield) | **port C** (G6 → D6, G5 → D7, GND, 5 V) → the indoor unit's OpenTherm output (the wires that went to the boiler) |
| [Grove → Dupont cables, 4-pin, female / male 2.54 mm](https://botland.com.pl/przewody-polaczeniowe-grove/21690-grove-zestaw-5-przewodow-4-pin-2mm-przewody-zenskiemeskie-254mm-20cm-6972934173751.html) | port C → Slave shield; the loose wires from the screw terminal to the Master shield and the regulator |
| [M5Stack Isolated RS485 Unit](https://botland.com.pl/moduly-unit-moduly-komunikacyjne/19118-izolowany-modul-nadawczo-odbiorczy-rs485-modul-rozszerzen-unit-do-modulow-deweloperskich-m5stack-5904422363673.html) no. 1 | **port B** (RX G8, TX G7) → F1 / F2, listening in parallel |
| [M5Stack Isolated RS485 Unit](https://botland.com.pl/moduly-unit-moduly-komunikacyjne/19118-izolowany-modul-nadawczo-odbiorczy-rs485-modul-rozszerzen-unit-do-modulow-deweloperskich-m5stack-5904422363673.html) no. 2 | **Grove AtomS3** socket next to USB-C (RX G1, TX G2) → zone bus (Modbus 9600 8E1), **120 Ω resistor across A-B** (as on the MAGIS D+/D- bus) |

![TRIO HYDRO HYBRID: OpenTherm gateway, F1/F2 and the zone bus on one AtomS3 Lite with the PortABC](images/en/trio-hydro-hybrid-wiring.png)

The TRIO HYDRO indoor unit is the OpenTherm master towards the boiler, the hub sits between them. The indoor unit has
its own mains supply, so the Slave shield does not have to power it. The `ot_3v3_supply` package is **not** used here –
G1 is taken by the zone bus and the regulator gives the 3.3 V. Shields and pins: [OpenTherm boilers](opentherm-hub.md#hardware).

**ELECTRIC** (no boiler) – no OpenTherm, so no shields and no regulator: the AtomS3 Lite with the PortABC and three
M5Stack Isolated RS485 Units on Grove cables, the ports as in the MAGIS PRO / COMBO V2 hub – **port A** zone bus
(RX G39, TX G38, 120 Ω across A-B), **port B** F1/F2 (RX G8, TX G7), **port C** the A26 panel bus T+ / T- (X105, RX G6 only, listen only, no resistor; `zone_listen` 19200 8E1). F1/F2 alone needs only the Grove AtomS3 socket, no
PortABC.

<img src="images/en/trio-hydro-electric-wiring.svg" alt="TRIO HYDRO ELECTRIC: the hub on the zone bus, F1/F2 and the A26 bus" width="100%">

## Configuration

| Version | Configuration file |
|---|---|
| **First test** – F1/F2 only, listen only, no PortABC (ELECTRIC and HYBRID) | [`examples/immergas-trio-hydro-f1f2-listen.yaml`](../examples/immergas-trio-hydro-f1f2-listen.yaml) ([open on GitHub](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/blob/main/examples/immergas-trio-hydro-f1f2-listen.yaml) · [download (raw)](https://raw.githubusercontent.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/main/examples/immergas-trio-hydro-f1f2-listen.yaml)) |
| **A26 panel bus (T+ / T-), listen only** – PortABC, RS485 unit on port C, no TX pin (19200 8E1; for D+ / D- set `zl_baud_rate: "9600"`) | [`examples/immergas-trio-hydro-zone-listen.yaml`](../examples/immergas-trio-hydro-zone-listen.yaml) ([open on GitHub](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/blob/main/examples/immergas-trio-hydro-zone-listen.yaml) · [download (raw)](https://raw.githubusercontent.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/main/examples/immergas-trio-hydro-zone-listen.yaml)) |
| **A26 gateway (T+ / T-), experimental** – a **second** AtomS3 Lite + PortABC, two RS485 units in series (port C → A26, port B → controller), read only | [`examples/immergas-trio-hydro-a26-gateway.yaml`](../examples/immergas-trio-hydro-a26-gateway.yaml) ([open on GitHub](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/blob/main/examples/immergas-trio-hydro-a26-gateway.yaml) · [download (raw)](https://raw.githubusercontent.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/main/examples/immergas-trio-hydro-a26-gateway.yaml)) |
| **HYBRID** – OpenTherm gateway + F1/F2 + zone bus | [`examples/immergas-trio-hydro.yaml`](../examples/immergas-trio-hydro.yaml) ([open on GitHub](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/blob/main/examples/immergas-trio-hydro.yaml) · [download (raw)](https://raw.githubusercontent.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/main/examples/immergas-trio-hydro.yaml)) |
| **ELECTRIC** – F1/F2 + zone bus | [`examples/immergas-trio-hydro-electric.yaml`](../examples/immergas-trio-hydro-electric.yaml) ([open on GitHub](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/blob/main/examples/immergas-trio-hydro-electric.yaml) · [download (raw)](https://raw.githubusercontent.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/main/examples/immergas-trio-hydro-electric.yaml)) |

The pins match the diagrams above. Everything starts **passive** except the OpenTherm gateway (it relays the indoor
unit's frames to the boiler): F1/F2 with `f1f2_transmit: "false"` (listen only) and the zone bus emulation switches
off – the hub only listens. The `ot_3v3_supply` package is not used (the regulator gives the 3.3 V).

1. Copy the file into your ESPHome folder and add the secrets it uses to `secrets.yaml`: `wifi_ssid`, `wifi_password`,
   `immergas_trio_api_key`, `immergas_trio_ota_password`.
2. Flash (USB the first time) and add the device in Home Assistant.
3. Check the OpenTherm boiler and room unit connection (HYBRID) and the F1/F2 and zone bus sniffers in the
   diagnostics – then record the logs ([Collecting logs](collecting-logs.md)).

## F1 / F2 on a TRIO HYDRO – first results

The first test ran on a **TRIO HYDRO HYBRID 8** (listen only, November 2026,
[issue #8](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/issues/8)). The Samsung side is decoded as
on the MAGIS, with these differences (details in the [F1/F2 PDU map](ff-nasa-pdu-map.md#trio-hydro-hybrid-8)):

- The indoor unit is at **`20.00.00`** – the TRIO examples set `f1f2_indoor_address: "20.00.00"` (with the MAGIS default
  20.00.01 most indoor values stay empty).
- The examples load two TRIO packages: **`f1f2_trio`** (the outdoor unit's water sensors every ~11 s and a faster delta T,
  thermo demand, real operation mode, temperature limits) and **`f1f2_fsv_passive`** (FSVs the TRIO broadcasts, read
  without sending anything).
- **DHW, pump and 3-way valve are run by the Immergas electronics:** the Samsung DHW / pump / valve entities stay at 0
  in DHW mode. A DHW cycle shows on F1 / F2 only as the water target (`0x4247`) going up to the DHW setpoint.
- **Samsung MIM board** (the small board with the 2-digit display): on a MAGIS it stayed silent on F1 / F2 with its
  rotary switch at 0 and started at 1 (indoor address 20.00.01, read only at power-up). The TRIO in issue #8 talks
  at 20.00.00 with the switch at 0. If F1 / F2 stays silent and only the red LED is on, check the rotary switch.
- **Outdoor current** (`0x8217`) is the compressor current, about half of the mains current; the power values are
  one-minute sums, about 50 s behind a meter.
- **Silent Mode and heat pump power reduction (A26) are two functions:** Silent Mode = `0x4046` (*Silent Mode*, since
  1.13.0), limit 58 → 36 Hz. Power reduction = `0x428D` with the percentage, limit = 58 Hz × %; the A26 sends at least
  30 % and in 10 % steps, and the change reaches F1 / F2 up to ~3 min later. On a TRIO the MAGIS entity names mean:
  *Night function (U11) active* = power reduction on, *Night capacity limit* = its percentage, *Compressor night limit (U11)* =
  power reduction enabled (also at 100 %).
- **Active READs (December 2026, 532 READs, one retry, no errors):** flow, thermal power / energy, pump, flow switch and
  running-hour counters answer "not available" or a constant, as on the MAGIS; only `0x8414` (electrical energy) is
  real. No FSV changes whatever is set on the A26 (pump ΔT 5 → 6 °C left FSV 4052 at 5.0), 15 FSVs answer "not
  available". The active water setpoint is `0x4247` (`0x4202` follows it), not `0x4201`.
- **Heat pump power on the A26** (1.14.0, candidate): *Heat pump power (A26 formula, candidate)* in `f1f2_trio` =
  floor((f − 10) × 100 / 48) of the compressor frequency – it matched 12 / 39 / 54 % at 16 / 29 / 36 Hz.
- **Optional package `f1f2_trio_fsv`** (1.14.0, sends READs – needs `f1f2_transmit: "true"` and the NASA connection +
  Emulate EHS panel switches): FSV 4013, 4051–4053, 5051 and 5011–5019 (1.15.0; 1061–1064 answer "not available"), plus *FSV info*:
  reads any FSV by its number with `0x4612` (value, range and type to the log and *FSV info - last answer*). Not
  together with `f1f2_fsv`; together with `f1f2_fsv_passive` is fine.
- **PDU tester** (1.15.0, package `f1f2_pdu_tester`): read any NASA message by its hex id from Home Assistant (indoor,
  outdoor or a custom address, optional payload) – no YAML change and no reflash for each test. Read-only.
- **Water temperatures from the outdoor unit** (1.16.0): `0x82E0` / `0x82DF` / `0x82DE` and *Flow Temp Delta (outdoor
  unit sensors)* are the default, because they update every ~11 s. The indoor `0x4238` / `0x4204` / `0x4236` /
  `0x4205` carry the same values every ~40 s and are hidden by default, with the indoor *Flow Temp Delta*.
  **Depends on the outdoor unit:** on a TRIO PACK ELECTRIC 9 with an AUDAX PRO 9 V2 the outdoor unit sends
  `0x82DE` / `0x82DF` / `0x82E0` as 65036 (no sensor), as on a MAGIS (issue #12). If *Outdoor Unit Water In / Out*
  stay unknown, enable the indoor sensors and the indoor *Flow Temp Delta* (remove the `disabled_by_default`
  overrides in your YAML) and hide the outdoor ones.
- **Hidden by default** (1.15.0): *Water Pump* (`0x4089`, stays 0 on a TRIO).
- Existing entities in Home Assistant keep their enabled / disabled state: change them under Settings → Devices.

<a id="iu23"></a>

## Gas boiler through the IU23, listen only (HYBRID)

Package **`trio_iu23`** (1.17.0, names and the CH setpoint 1.18.0, [issue #11](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/issues/11)). On a HYBRID 8 the controller talks to the boiler through the **IU23** interface on
D+ / D- (slave 21). The hub already listens there, so it can read the boiler without an OpenTherm gateway, extra hardware
or a single frame sent. The map was confirmed by a tester on a HYBRID 8 with a VICTRIX TERA 24 Plus V2 (CH and DHW cycles,
the boiler's diagnostic menu, the A26 modes, an active read-only scan).

| Entities | Status |
|---|---|
| flow, return, delta T, DHW tank temperature, burner modulation, requested flow setpoint (= d1.7), requested DHW setpoint, burner / heating / DHW active, heating / DHW enabled, CH / DHW setpoint limits, connection | confirmed |
| cooling enabled | confirmed, disabled by default |
| boiler fault, register 17 (maybe the fault code) | candidates |
| outdoor temperature, CH2 active, diagnostic | candidates, disabled by default |

- It has no UART of its own: load it next to the package that listens on D+ / D- and set `iu_uart_id`: `dd_uart` (default,
  the `dd_` packages) or `zl_uart` (`zone_listen` on D+ / D-). Not on the A26 bus, where slave 21 is another device.
- Names: add one `packages/lang/iu_xx.yaml`. The HYBRID example loads both; in the ELECTRIC and zone-listen examples they
  are commented out, with a note when to use them.
- *Requested* setpoints are what the controller sends to the boiler, not the A26 settings. *Requested DHW setpoint*: 10 °C at
  rest, the A26 setpoint + 3 °C when DHW starts, then the A26 setpoint.
- *Enabled* (coils 1–3, written by the controller: winter = heating + DHW, summer = DHW, + cooling) is not the same as
  *active* (coils 50–52, the boiler's state). DHW stays enabled whatever DHW generator is chosen.
- *Burner modulation* outside 0–100 % (seen after big power changes) is not published: the last valid value stays, 0 % with the
  burner off. The raw value goes to the DEBUG log.
- Every register and coil without an entity is written to the log (tag `iu23`) with each change. All values:
  [register map](trio-hydro-register-map.md#iu23).
- 1.18.0 renamed most entities (e.g. *Flame* → *Burner active*), so Home Assistant creates them anew.
- The cards do not use these entities.

<a id="a26-gateway"></a>

## A26 gateway, experimental (1.19.0)

Package **`trio_a26_gateway`** with the component **`trio_gateway`** ([issue #10](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/issues/10)). The listener sees most values only while
their A26 menu is open. The gateway sits **in series** on T+ / T- and can ask the controller for them itself.

```
A26 ── T+ / T- ── RS485 unit (port C) ─ AtomS3 Lite ─ RS485 unit (port B) ── T+ / T- ── controller (X105)
```

- **A separate device:** a second AtomS3 Lite + ATOMIC PortABC + two M5Stack Isolated RS485 Units, its own USB supply.
  The ESP32-S3 has three UARTs; on the HYBRID hub they are all in use. That hub stays as it is.
- **Wiring:** cut T+ / T- between the A26 and X105. The A26 side goes to the unit on port C (TX G5 / RX G6), the controller
  side to the unit on port B (TX G7 / RX G8), T- → A and T+ → B on both, no resistor. **+Vdc / GND of the A26 stay
  connected directly**, the gateway does not supply the A26.
- **Pass-through:** the A26 stays the master. Every frame is received whole and sent on unchanged, in both directions
  (about one frame time of delay: ~5 ms for a request, up to ~25 ms for a long reply). Frames with a bad CRC are passed on
  too and counted. If a transceiver hears its own transmission, the echo is dropped.
- **Read extra blocks** (switch, **off** by default): at most **one** FC03 read after each A26 transaction, 40 ms into the
  ~300 ms of silence, and none while the A26 is silent. An A26 frame that arrives during such a read waits for its end
  (*Delayed A26 frames*, *Max. added delay*). A block the controller refuses (exception) is not asked again until a
  restart. The blocks are in the package (2000–2016, 2090–2095, 2100, 3000–3006, 3016–3020, 3027–3034, 4551–4568, 4591).
- **No write path:** the component can only build an FC03 request. The A26's own writes pass through and are logged
  (`WRITE`).
- **Log and register table** as in `zone_listen` (tag `tg`): `POLL`, `NEW`, `CHG`, `WRITE`, `EXC`, *Dump register table*;
  *Log raw frames* shows every frame with its direction (`A26 >`, `UNIT<`, `GW  >`, `GW  <`) at DEBUG level.
- **Diagnostics:** A26 / controller frames, CRC errors, *Controller response time* (end of the request → whole reply,
  measured on the device), gateway reads OK / failed, registers seen, *A26 active*, *Controller answering*.
- **No value entities yet.** Template sensors can read the table: `id(tg_gateway).value(3000, 0.1, true)` (register,
  scale, signed; `NAN` when not seen yet). Entities for the known registers come in a later release.

> ⚠️ While the gateway is off, restarting or being updated, the **A26 is cut off from the controller** and shows a
> communication fault. Keep the wiring easy to put back to a direct connection (e.g. a terminal block where the two
> T+ / T- pairs can be joined again), and update the gateway when the heating can wait a minute.

First test: flash with *Read extra blocks* off. *A26 frames* and *Controller frames* grow at the same pace, *CRC errors*
stays at 0, the A26 works as before → then turn *Read extra blocks* on and watch *Gateway reads failed* and *Max. added
delay*.

## What a tester would do

1. **Electric part first, read only.** The RS485 unit on F1 / F2 in parallel (it only listens), as on the
   [MAGIS PRO / COMBO V2](magis-pro-combo-v2.md#wiring). Compressor, refrigerant circuit, defrost, flow and outdoor
   temperatures, power – and a raw log of what the Samsung outdoor unit sends.
   Configuration: the *First test* file above; it sends nothing on the bus.
2. **HYBRID: the OpenTherm gateway** between the indoor unit and the VICTRIX TERA 24 PLUS (see
   [OpenTherm boilers](opentherm-hub.md#two-modes)): what the indoor unit asks the boiler for, flame, modulation, faults.
3. **The A26 bus and the zone bus, recording only.** A log of the Modbus traffic on T+ / T- (indoor unit ↔ A26) and
   on D+ / D- (zone panel, Dominus), to check whether they match the MAGIS BMS and zone panel maps. Configuration:
   *A26 panel bus (T+ / T-), listen only* above – package `zone_listen`, the UART has no TX pin. It finds the frames
   by their Modbus CRC and logs each poll once (`POLL`), every write (`WRITE`) and every changed register (`CHG`) with
   the slave address.
   - T+ / T- on a TRIO: 19200 8E1, the indoor unit answers as slave 21 (the default in the example); D+ / D-:
     `zl_baud_rate: "9600"`.
   - *Valid frames* grows and *Junk bytes* stays near 0 = the right settings. Otherwise swap A / B, then try the
     other baud rate, then `zl_parity: NONE`.
   - Leave it ~30 min untouched, press *Dump register table*, then change one thing at a time on the A26 and note
     the time.
   - A board with a direction (DE / RE) pin, e.g. Waveshare ESP32-S3-RS485-CAN (GPIO21): hold that pin **low from
     boot**. Left floating, the board can drive the bus and disturb it. The M5Stack Isolated RS485 Unit has no such pin.
   - What is already known: [TRIO HYDRO register map](trio-hydro-register-map.md).
   - F1 / F2 already on port B of the same AtomS3: add `packages/zone_listen.yaml` to that configuration instead.

What to record: [Collecting logs](collecting-logs.md).

> ⚠️ The buses are inside the units and connect to mains-powered electronics. Disconnect the power before you open
> anything, and leave the wiring to someone qualified. Connecting third-party hardware may affect the warranty.
