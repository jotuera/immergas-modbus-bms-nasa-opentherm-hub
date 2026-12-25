# TRIO HYDRO – mapa rejestrów (A26 i IU23)

[English](trio-hydro-register-map.md) · **Polski**

Powrót do [TRIO HYDRO](trio-hydro.pl.md).

Źródło: nagrania magistral i próby w menu, które FrancescoC87 wykonał na **TRIO HYDRO HYBRID 8** (sterownik 8.11, A26
2.00), [issue #10](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/issues/10) i [issue #11](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/issues/11), porównane z mapą MAGIS. **Jedno urządzenie, tylko odczyt** – hub dekoduje
IU23 (pakiet `trio_iu23`, 1.17.0), rejestry A26 można czytać przez eksperymentalną [bramkę](trio-hydro.pl.md#a26-gateway) (`trio_a26_gateway`, 1.19.0), jeszcze bez encji. *kand.* = kandydat, niepotwierdzony. Adresy dziesiętne, tak jak w ramkach.

## Magistrala A26 – T+ / T- (X105)

Modbus RTU, **19200 8E1**. **Masterem jest A26**, sterownik jednostki wewnętrznej to **slave 21**. Funkcje 03, 06, 16.

- A26 pyta o większość wartości **tylko przy otwartym ich menu**. Na ekranie głównym czyta tryb, strefę, nastawy,
  temperaturę zewnętrzną, usterkę i zegar, więc bierny nasłuch widzi przepływ, COP, moc i stany tylko od czasu do czasu.
- Numery są inne niż w mapie T- / T+ MAGIS (sprężarka 4557 zamiast 4558, zawór rozprężny 4565 zamiast 4557, przepływ 4560
  zamiast 3054): pakiety `tt_` nie pasują i nie mogą tu być drugim masterem.
- Zmiana jednej nastawy instalatora CWU zapisuje cały blok 4402–4411 (FC16). Inne bloki FC16: 2305 × 4, 4456 × 3,
  4459 × 6, 4465 × 3.
- Niedostępne: 65535 w części rejestrów, w innych prawdopodobnie 55536 / 55537.

### Ekran główny i stan

| Rejestr | Znaczenie | Wartość |
|---|---|---|
| 2000 | tryb pracy | 0 standby, 1 lato, 2 chłodzenie, 3 zima |
| 2001 | flagi: bit 2 = aktywna usterka; bit 0 = żądanie CWU (jak w MAGIS) – *kand.* | bity |
| 2005 / 2006 | temperatura / wilgotność w pokoju, zapisuje A26 | × 0,1 °C / % |
| 2010 | strefa 1: bit 1 auto, bit 2 ręczny, bit 3 żądanie, bit 6 komfort, bit 7 eko – *kand.* | bity |
| 2011 / 2012 | temperatura / wilgotność w pokoju, odczyt zwrotny | × 0,1 °C / % |
| 2015 | nastawa pokojowa – *kand.* | × 0,1 °C |
| 2016 | nastawa zasilania | ze znakiem, × 0,1 °C |
| 2090 | stan programu CWU (MAGIS: 4 ręczny, 64 komfort, 128 eko) – *kand.* | bity |
| 2095 | nastawa CWU | × 0,1 °C |
| 2100 | kod usterki, 0 = brak | surowa |
| 2105 | selektor serwisu / menu, zapisuje A26 – nie zapisywać – *kand.* | surowa |

### Nastawy strefy 1 i CWU

| Rejestr | Znaczenie | Wartość |
|---|---|---|
| 2210 / 2211 | nastawa pokojowa ogrzewania komfort / eko | × 0,1 °C |
| 2212 / 2213 | nastawa zasilania ogrzewania / offset | ze znakiem, × 0,1 °C |
| 2214 / 2215 | nastawa pokojowa chłodzenia komfort / eko | × 0,1 °C |
| 2216 | nastawa wilgotności w chłodzeniu | % |
| 2217 / 2218 | nastawa zasilania chłodzenia / offset | ze znakiem, × 0,1 °C |
| 2219 | tryb strefy | 0 auto, 1 ręczny, 2 wyłączona |
| 2230 / 2231 | ręczna nastawa pokojowa ogrzewanie / chłodzenie | × 0,1 °C |
| 2290 / 2291 / 2294 | nastawa CWU komfort / eko / ręczna | × 0,1 °C |
| 2296 | CWU boost | 0 / 1 |
| 2700 | program CWU | 0 ręczny, 1 auto |

### Menu użytkownika

| Rejestr | Znaczenie | Wartość |
|---|---|---|
| 2701–2703 | wyłączenie pompy ciepła, początek, koniec | surowa |
| 2704 | wyłączenie integracji | 0 / 1 |
| 2705–2711 | wygrzewanie jastrychu: dni przy min., wzrost %, dni przy maks., spadek %, min., maks., wł. / wył. | 2709 / 2710 × 0,1 °C |
| 2719–2721 | ograniczenie mocy pompy: aktywne, początek, koniec | zapis czasu jeszcze nieznany |
| 4456–4458 | cena prądu F1 / F2 / F3 | × 0,01 €/kWh |
| 4459 / 4461 / 4463 | początek F1 / F2 / F3 | minuty od północy |
| 4465 / 4466 / 4467 | rodzaj gazu / jednostka / cena | cena × 0,01 € |

### Menu instalatora

| Rejestr | Znaczenie | Wartość |
|---|---|---|
| 4110–4119 | definicja strefy 1: typ, pilot, modulacja z czujnika, termostat, punkt rosy, osuszacz | 4117–4119 w pełnych °C |
| 4201 / 4204 | sonda zewnętrzna: źródło (0 brak, 1 jedn. zewnętrzna, 2 kocioł, 3 jedn. wewnętrzna) / korekta | ze znakiem, × 0,1 °C |
| 4202 | model pompy ciepła | 1 = HP 5, 2 = HP 8, 3 = HP 12 |
| 4211 | wersja TRIO | 0 ELECTRIC, 1 HYBRID |
| 4218 | supervisor instalacji | 0 brak, 1 Dominus, 2 BMS |
| 4219–4222 | pompa obiegowa: tryb (0 maks., 1 modulacja), min. %, maks. %, ΔT | ΔT w pełnych °C |
| 4223 / 4224 | ograniczenie mocy dostępne / limit | 0 / 1, % |
| 4227–4230 | fotowoltaika: czasy i korekty | surowa |
| 4254–4256 | tryb cichy: włączony, początek, koniec | zapis czasu jeszcze nieznany |
| 4350–4353 | krzywa grzania: min. / maks. zasilanie, min. / maks. zewnętrzna | ze znakiem, × 0,1 °C |
| 4360–4363 | krzywa chłodzenia, ta sama kolejność | ze znakiem, × 0,1 °C |
| 4370 | regulacja pogodowa strefy 1 | 0 / 1 |
| 4402 | histereza CWU | × 0,1 °C |
| 4403–4405 | antylegionella: wł., początek (minuty od północy), dzień (1 = poniedziałek) | surowa |
| 4407–4411 | priorytet (0 CWU), maks. czas CWU, maks. czas antylegionelli, offset zasilania CWU (× 0,1 °C), optymalizacja | surowa |
| 4451 / 4452 | min. temperatura zewnętrzna dla integracji CWU / CO | ze znakiem, × 0,1 °C |
| 4468 / 4469 | czas oczekiwania integracji CO / CWU | min |
| 4480 / 4481 | czas priorytetu CWU / CO | min |
| 4453–4455, 4460, 4479 | tryby integracji (pompa, pompa + kocioł, sam kocioł) – nierozszyfrowane – *kand.* | surowa |

### Menu informacji

| Rejestr | Znaczenie | Wartość |
|---|---|---|
| 3000 / 3001 | woda z pompy: zasilanie / powrót | ze znakiem, × 0,1 °C |
| 3002 | temperatura zewnętrzna | ze znakiem, × 0,1 °C |
| 3003 / 3004 | wyliczona nastawa instalacji / nastawa strefy 1 – *kand.* | × 0,1 °C |
| 3005 / 3006 | zasilanie strefy 1 / punkt rosy | ze znakiem, × 0,1 °C |
| 3016 | temperatura CWU (3043 wygląda na kopię) – *kand.* | × 0,1 °C |
| 3017 | moc pompy ciepła; wszystkie próbki pasują do floor((Hz − 10) × 100 / 48) | % |
| 3018 | tryb pompy, 2 = ogrzewanie | surowa |
| 3019 / 3020 | minimalny COP / COP, 65535 = niedostępne | × 0,001 |
| 3027 / 3028 / 3029 | MAGIS: pompa wyłączona z pracy / zawór 3-drogowy (1 = CWU) / zasilanie kotła – *kand.* | surowa |
| 3031 / 3038 | oprogramowanie: sterownik (811 = 8.11) / wyświetlacz | surowa |
| 3033 / 3034 | godziny pracy: integracja / pompa ciepła | h |
| 3110–3203 | ostatnie 10 usterek, co 10 adresów: kod, czas, dzień / miesiąc, rok – *kand.* | surowa |

### Menu pompy ciepła (blok 4551 × 18)

| Rejestr | Znaczenie | Wartość |
|---|---|---|
| 4551 | tłoczenie sprężarki (`0x820A`) | ze znakiem, × 0,1 °C |
| 4554 | czynnik na wymienniku (`0x82DE`) | ze znakiem, × 0,1 °C |
| 4555 | wymiennik zewnętrzny (`0x8218`) | ze znakiem, × 0,1 °C |
| 4556 | temperatura zewnętrzna (`0x8204`) | ze znakiem, × 0,1 °C |
| 4557 | częstotliwość sprężarki (`0x8238`) | Hz |
| 4560 | przepływ wody | l/h |
| 4562 / 4563 / 4564 | stan systemu / integracji / wyjść: 0 / 200 / 0 postój, 6 / 230 / 306 ogrzewanie | surowa |
| 4565 | zawór rozprężny (`0x8229`) | kroki |
| 4566 | prąd falownika (`0x8217`) | × 0,1 A |
| 4567 | obroty wentylatora, raczej zadane (`0x823D`) | obr./min |
| 4569–4582 | wersje płyt: numer, dzień / miesiąc, rok | surowa |
| 4591 | nastawa pompy ciepła | × 0,1 °C |

### Zegar i programy

| Rejestr | Znaczenie | Wartość |
|---|---|---|
| 2300 / 2302 / 2303 | zegar: dzień tygodnia (3 bity) godzina (5) minuta (8) / dzień, miesiąc / rok | surowa |
| 2305–2308 | te same pola do ustawienia zegara, jeden blok FC16 | surowa |
| 2310–2347 | 4 profile dobowe (jak w MAGIS: starszy bajt godzina, młodszy minuta) – *kand.* | surowa |
| 2410–2416 / 2490–2496 | dzień tygodnia → profil: strefa 1 / CWU – *kand.* | surowa |
| 2601–2606 | urlop: początek, koniec, wł. / wył. – *kand.* | surowa |

### Ograniczenie mocy na F1 / F2

Sterownik wysyła limit do jednostki zewnętrznej jako `0x428D` = `0x0100` + %. Z 10 % na A26 zrobiło się 30 %, a z 65 %
60 %, czyli używa co najmniej 30 % i kroków po 10 %. Limit częstotliwości (`0x8239`) to 58 Hz × % zaokrąglone w dół:
17 / 29 / 34 / 46 / 58 Hz przy 30 / 50 / 60 / 80 / 100 %. FSV 5051 zostaje na 0.

## D+ / D- (X102)

9600 bodów; oba zgłoszenia podają różnie 8E1 i 8N2, więc parzystość jest do potwierdzenia. Masterem jest sterownik.

| Slave | Urządzenie |
|---|---|
| 21 | interfejs kotła **IU23** (HYBRID) |
| 30 | płytka interfejsu Samsung, te same rejestry wejściowe co slave 0x1E w MAGIS |
| 51 | Dominus |
| 52 | odpytywany tylko przy *supervisor = BMS* (FC01, 2018 × 2), bez odpowiedzi: pewnie bramka BMS 3.031052 |

### IU23

IU23 **nie** używa mapy BMS kotłów gazowych. Jego rejestry to Data-ID OpenTherm w postaci Modbus, a cewki to bity statusu
Data-ID 0 w tej samej kolejności. Pakiet [`trio_iu23`](trio-hydro.pl.md#iu23) robi z nich encje, tylko z nasłuchu.

| Adres | Znaczenie | Wartość | Data-ID OpenTherm |
|---|---|---|---|
| HR 1 | żądana temperatura zasilania CO (zapis) = d1.7 na kotle | f8.8 °C | 1 |
| HR 2 | żądana nastawa CWU (zapis) | f8.8 °C | 56 |
| HR 11 / 12 | zasilanie / powrót kotła | f8.8 °C | 25 / 28 |
| HR 13 | temperatura zasobnika CWU | f8.8 °C | 26 |
| HR 14 | temperatura zewnętrzna, `0x7FFF` = brak sondy – *kand.* | f8.8 °C | 27 |
| HR 15 / 16 | limity nastawy CWU / CO (np. 65 / 10, 45 / 25 = t1 / t0) | maks., min. (bajty) | 48 / 49 |
| HR 17 | dotąd zawsze 0, może kod usterki – *kand.* | surowa | 5 ? |
| HR 18 | względna modulacja palnika; wartości spoza 0–100 % po dużych zmianach mocy nie są prawdziwe | f8.8 % | 17 |
| HR 3–7 / 19 / 20 / 21 | 0 / zawsze `0xFCAC` / = HR 13 / `0x7FFF` (aktywny skan) | surowa | – |
| cewka 50 / 51 / 52 | ogrzewanie aktywne / CWU aktywna / palnik pracuje | FC01 | 0, bity slave 1 / 2 / 3 |
| cewka 49 / 54 / 55 | usterka / CO2 aktywne / diagnostyka – *kand.* | FC01 | 0, bity slave 0 / 5 / 6 |
| cewka 53, 56–64 | czytelne, znaczenie nieznane | FC01 | – |
| cewka 1 / 2 / 3 | ogrzewanie / CWU / chłodzenie włączone (zapis): czuwanie 0 0 0, lato 0 1 0, lato + chłodzenie 0 1 1, zima 1 1 0 | FC15 | 0, bity master 0–2 |
| cewka 4–7 | OTC, zezwolenie CO2, lato / zima, blokada CWU (zapis) – *kand.* | FC15 | 0, bity master 3–6 |

Przy nastawie CWU 45 °C na A26 sterownik zapisuje 10 °C w spoczynku, 48 °C na starcie CWU, 45 °C po ok. 3 minutach i znowu
10 °C na końcu.

Aktywny skan (adapter USB-RS485 na samym IU23, tylko odczyt): **9600 8N2, adres 21** działa także dla mastera. FC03
odpowiada dla HR 1–7 i 11–21, FC01 dla cewek 49–64, reszta daje wyjątek 02; FC02 i FC04 dają wyjątek 01. Cewek 1–7 nie da
się czytać przez FC01. Odczyty więcej niż sześciu rejestrów naraz czasem nie dostawały odpowiedzi, pojedyncze rejestry
działały pewnie. Nie znaleziono temperatury spalin, obrotów wentylatora i pompy, jonizacji ani TSP: do tego potrzebna jest
strona OpenTherm / IMG-Bus.
