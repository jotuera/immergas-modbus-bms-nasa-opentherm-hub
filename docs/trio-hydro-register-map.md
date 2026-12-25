# TRIO HYDRO – register map (A26 and IU23)

**English** · [Polski](trio-hydro-register-map.pl.md)

Back to [TRIO HYDRO](trio-hydro.md).

Source: the bus captures and menu tests FrancescoC87 made on a **TRIO HYDRO HYBRID 8** (controller 8.11, A26 2.00),
[issue #10](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/issues/10) and [issue #11](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/issues/11), compared with the MAGIS map. **One unit, reading only** – the hub decodes
the IU23 (package `trio_iu23`, 1.17.0), the A26 registers can be read through the experimental [gateway](trio-hydro.md#a26-gateway) (`trio_a26_gateway`, 1.19.0), no entities yet. *cand.* = a candidate, not confirmed. Addresses are decimal, as sent in the frames.

## A26 bus – T+ / T- (X105)

Modbus RTU, **19200 8E1**. The **A26 is the master**, the indoor unit's controller is **slave 21**. Functions 03, 06, 16.

- The A26 asks for most values **only while their menu is open**. On the main screen it reads the mode, zone, setpoints,
  outdoor temperature, fault and clock, so a passive listener sees flow, COP, power and states only now and then.
- The numbers differ from the MAGIS T- / T+ map (compressor 4557 instead of 4558, expansion valve 4565 instead of 4557,
  flow 4560 instead of 3054): the `tt_` packages do not fit, and they must not be a second master here.
- Changing one DHW installer setting writes the whole block 4402–4411 (FC16). Other FC16 blocks: 2305 × 4, 4456 × 3,
  4459 × 6, 4465 × 3.
- Not available: 65535 for some registers, probably 55536 / 55537 for others.

### Main screen and status

| Register | Meaning | Value |
|---|---|---|
| 2000 | operating mode | 0 standby, 1 summer, 2 cooling, 3 winter |
| 2001 | flags: bit 2 = active fault; bit 0 = DHW request (as on a MAGIS) – *cand.* | bits |
| 2005 / 2006 | room temperature / humidity, written by the A26 | × 0.1 °C / % |
| 2010 | zone 1: bit 1 auto, bit 2 manual, bit 3 demand, bit 6 comfort, bit 7 economy – *cand.* | bits |
| 2011 / 2012 | room temperature / humidity, read back | × 0.1 °C / % |
| 2015 | room setpoint – *cand.* | × 0.1 °C |
| 2016 | water flow setpoint | signed, × 0.1 °C |
| 2090 | DHW program state (MAGIS: 4 manual, 64 comfort, 128 economy) – *cand.* | bits |
| 2095 | DHW setpoint | × 0.1 °C |
| 2100 | fault code, 0 = none | raw |
| 2105 | service / menu selector, written by the A26 – do not write – *cand.* | raw |

### Zone 1 and DHW settings

| Register | Meaning | Value |
|---|---|---|
| 2210 / 2211 | heating room setpoint comfort / economy | × 0.1 °C |
| 2212 / 2213 | heating flow setpoint / offset | signed, × 0.1 °C |
| 2214 / 2215 | cooling room setpoint comfort / economy | × 0.1 °C |
| 2216 | cooling humidity setpoint | % |
| 2217 / 2218 | cooling flow setpoint / offset | signed, × 0.1 °C |
| 2219 | zone mode | 0 auto, 1 manual, 2 off |
| 2230 / 2231 | manual room setpoint heating / cooling | × 0.1 °C |
| 2290 / 2291 / 2294 | DHW setpoint comfort / economy / manual | × 0.1 °C |
| 2296 | DHW boost | 0 / 1 |
| 2700 | DHW program | 0 manual, 1 auto |

### User menu

| Register | Meaning | Value |
|---|---|---|
| 2701–2703 | heat pump disable, start, end | raw |
| 2704 | integration disable | 0 / 1 |
| 2705–2711 | screed heating: days at min, rise %, days at max, fall %, min, max, on / off | 2709 / 2710 × 0.1 °C |
| 2719–2721 | heat pump power reduction: active, start, end | time not known yet |
| 4456–4458 | electricity price F1 / F2 / F3 | × 0.01 €/kWh |
| 4459 / 4461 / 4463 | start of F1 / F2 / F3 | minutes since midnight |
| 4465 / 4466 / 4467 | gas type / unit / price | price × 0.01 € |

### Installer menu

| Register | Meaning | Value |
|---|---|---|
| 4110–4119 | zone 1 definition: type, remote control, sensor modulation, thermostat, dew point, dehumidifier | 4117–4119 in whole °C |
| 4201 / 4204 | outdoor probe: source (0 none, 1 outdoor unit, 2 boiler, 3 indoor unit) / correction | signed, × 0.1 °C |
| 4202 | heat pump model | 1 = HP 5, 2 = HP 8, 3 = HP 12 |
| 4211 | TRIO version | 0 ELECTRIC, 1 HYBRID |
| 4218 | system supervision | 0 none, 1 Dominus, 2 BMS |
| 4219–4222 | circulation pump: mode (0 max, 1 modulating), min %, max %, ΔT | ΔT in whole °C |
| 4223 / 4224 | power reduction enabled / limit | 0 / 1, % |
| 4227–4230 | photovoltaic function: times and corrections | raw |
| 4254–4256 | Silent Mode: enabled, start, end | time not known yet |
| 4350–4353 | heating curve: min / max flow, min / max outdoor | signed, × 0.1 °C |
| 4360–4363 | cooling curve, same order | signed, × 0.1 °C |
| 4370 | zone 1 weather compensation | 0 / 1 |
| 4402 | DHW hysteresis | × 0.1 °C |
| 4403–4405 | anti-legionella: on, start (minutes since midnight), weekday (1 = Monday) | raw |
| 4407–4411 | priority (0 DHW), max DHW time, max legionella time, DHW flow offset (× 0.1 °C), optimisation | raw |
| 4451 / 4452 | min. outdoor temperature for DHW / heating integration | signed, × 0.1 °C |
| 4468 / 4469 | integration waiting time heating / DHW | min |
| 4480 / 4481 | priority time DHW / heating | min |
| 4453–4455, 4460, 4479 | integration modes (heat pump, heat pump + boiler, boiler only) – not decoded – *cand.* | raw |

### Information menu

| Register | Meaning | Value |
|---|---|---|
| 3000 / 3001 | heat pump water outlet / return | signed, × 0.1 °C |
| 3002 | outdoor temperature | signed, × 0.1 °C |
| 3003 / 3004 | calculated system setpoint / zone 1 setpoint – *cand.* | × 0.1 °C |
| 3005 / 3006 | zone 1 flow / dew point | signed, × 0.1 °C |
| 3016 | DHW temperature (3043 looks like a copy) – *cand.* | × 0.1 °C |
| 3017 | heat pump power; all samples fit floor((Hz − 10) × 100 / 48) | % |
| 3018 | heat pump mode, 2 = heating | raw |
| 3019 / 3020 | minimum COP / COP, 65535 = not available | × 0.001 |
| 3027 / 3028 / 3029 | MAGIS: heat pump excluded / 3-way valve (1 = DHW) / boiler flow – *cand.* | raw |
| 3031 / 3038 | firmware: controller (811 = 8.11) / display | raw |
| 3033 / 3034 | operating hours: integration / heat pump | h |
| 3110–3203 | last 10 faults, every 10 addresses: code, time, day / month, year – *cand.* | raw |

### Heat pump menu (block 4551 × 18)

| Register | Meaning | Value |
|---|---|---|
| 4551 | compressor discharge (`0x820A`) | signed, × 0.1 °C |
| 4554 | refrigerant at the heat exchanger (`0x82DE`) | signed, × 0.1 °C |
| 4555 | outdoor coil (`0x8218`) | signed, × 0.1 °C |
| 4556 | outdoor temperature (`0x8204`) | signed, × 0.1 °C |
| 4557 | compressor frequency (`0x8238`) | Hz |
| 4560 | water flow | l/h |
| 4562 / 4563 / 4564 | system / integration / output state: 0 / 200 / 0 stopped, 6 / 230 / 306 heating | raw |
| 4565 | expansion valve (`0x8229`) | steps |
| 4566 | inverter current (`0x8217`) | × 0.1 A |
| 4567 | fan speed, probably the target (`0x823D`) | rpm |
| 4569–4582 | board revisions: number, day / month, year | raw |
| 4591 | heat pump setpoint | × 0.1 °C |

### Clock and programs

| Register | Meaning | Value |
|---|---|---|
| 2300 / 2302 / 2303 | clock: weekday (3 bits) hour (5) minute (8) / day, month / year | raw |
| 2305–2308 | the same fields to set the clock, one FC16 block | raw |
| 2310–2347 | 4 daily profiles (as on a MAGIS: high byte hour, low byte minute) – *cand.* | raw |
| 2410–2416 / 2490–2496 | weekday → profile: zone 1 / DHW – *cand.* | raw |
| 2601–2606 | holiday: start, end, on / off – *cand.* | raw |

### Power reduction on F1 / F2

The controller sends the limit to the outdoor unit as `0x428D` = `0x0100` + %. On the A26 10 % became 30 % and 65 % became
60 %, so it uses at least 30 % and steps of 10 %. The frequency limit (`0x8239`) was 58 Hz × % rounded down: 17 / 29 /
34 / 46 / 58 Hz at 30 / 50 / 60 / 80 / 100 %. FSV 5051 stayed 0.

## D+ / D- (X102)

9600 baud; the two issues give 8E1 and 8N2, so the parity is still to be confirmed. The controller is the master.

| Slave | Device |
|---|---|
| 21 | **IU23** boiler interface (HYBRID) |
| 30 | Samsung interface board, the same input registers as slave 0x1E on a MAGIS |
| 51 | Dominus |
| 52 | asked only with *system supervision = BMS* (FC01, 2018 × 2), no answer: probably the BMS gateway 3.031052 |

### IU23

The IU23 does **not** use the gas boiler BMS map. Its registers are OpenTherm Data-IDs in Modbus form, and the coils are
the status bits of Data-ID 0 in the same order. The package [`trio_iu23`](trio-hydro.md#iu23) turns them into entities,
listen only.

| Address | Meaning | Value | OpenTherm Data-ID |
|---|---|---|---|
| HR 1 | requested CH flow setpoint (written) = d1.7 on the boiler | f8.8 °C | 1 |
| HR 2 | requested DHW setpoint (written) | f8.8 °C | 56 |
| HR 11 / 12 | boiler flow / return | f8.8 °C | 25 / 28 |
| HR 13 | DHW tank temperature | f8.8 °C | 26 |
| HR 14 | outdoor temperature, `0x7FFF` = no probe – *cand.* | f8.8 °C | 27 |
| HR 15 / 16 | DHW / CH setpoint limits (e.g. 65 / 10, 45 / 25 = t1 / t0) | max, min (bytes) | 48 / 49 |
| HR 17 | always 0 so far, maybe the fault code – *cand.* | raw | 5 ? |
| HR 18 | relative burner modulation; values outside 0–100 % after big power changes are not real | f8.8 % | 17 |
| HR 3–7 / 19 / 20 / 21 | 0 / always `0xFCAC` / = HR 13 / `0x7FFF` (active scan) | raw | – |
| coil 50 / 51 / 52 | heating active / DHW active / burner active | FC01 | 0, slave bits 1 / 2 / 3 |
| coil 49 / 54 / 55 | fault / CH2 active / diagnostic – *cand.* | FC01 | 0, slave bits 0 / 5 / 6 |
| coil 53, 56–64 | readable, meaning unknown | FC01 | – |
| coil 1 / 2 / 3 | heating / DHW / cooling enabled (written): standby 0 0 0, summer 0 1 0, summer + cooling 0 1 1, winter 1 1 0 | FC15 | 0, master bits 0–2 |
| coil 4–7 | OTC, CH2 enable, summer / winter, DHW blocking (written) – *cand.* | FC15 | 0, master bits 3–6 |

DHW setpoint 45 °C on the A26: the controller writes 10 °C at rest, 48 °C when DHW starts, 45 °C after about 3 minutes, and
10 °C again at the end.

Active scan (USB-RS485 adapter on the IU23 alone, read only): **9600 8N2, address 21** works for a master too. FC03 answers
for HR 1–7 and 11–21, FC01 for coils 49–64, everything else gives exception 02; FC02 and FC04 give exception 01. Coils 1–7
cannot be read with FC01. Reads of more than six registers at once timed out now and then, single registers were reliable.
No flue, fan, pump, ionisation or TSP values were found: those need the OpenTherm / IMG-Bus side.
