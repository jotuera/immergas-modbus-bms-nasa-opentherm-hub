# TRIO HYDRO (jednostka zewnętrzna Samsung + kocioł OpenTherm) – szukamy testerów

[English](trio-hydro.md) · **Polski**

Powrót do [przeglądu protokołów](../README.pl.md).

> **Planowany – szukamy testerów.** Konfiguracja jest gotowa, ale jeszcze niesprawdzona na urządzeniu. Ta strona zbiera to, co
> instrukcje Immergasa mówią o jego magistralach, i to, jak podłączyłby się hub. Jeśli masz TRIO HYDRO (ELECTRIC albo
> HYBRID 5 / 8 / 12) i chcesz pomóc, załóż zgłoszenie albo napisz do mnie – konfigurację sprawdzimy i dopasujemy razem
> przy pierwszej instalacji.

Immergas **TRIO HYDRO** to system z pompą ciepła monoblok: jednostka wewnętrzna (do zabudowy albo w szafce
technicznej, zasobnik 160 L) z jednostką zewnętrzną **UE HYDRO HP 5 / 8 / 12**. Wersja **HYBRID** dokłada kocioł
gazowy **VICTRIX TERA 24 PLUS**, którym jednostka wewnętrzna steruje po OpenTherm. To więc kolejny hub – te same
pakiety, inny zestaw magistral niż w MAGIS PRO / COMBO V2.

## Magistrale

Według instrukcji Immergasa *TRIO HYDRO 5-8-12*, *TRIO HYDRO sistema HYBRID 5-8-12* i *UE HYDRO HP 5-8-12*:

| Połączenie | Protokół | Co pokazują instrukcje | Hub |
|---|---|---|---|
| Jednostka zewnętrzna UE HYDRO HP ↔ płytka interfejsu jednostki zewnętrznej (A22) | **Samsung NASA, F1 / F2** | zaciski F1 / F2, przyciski K1–K4 z wyświetlaczem 7-segmentowym (Tx / Rx), błędy 101 / 201 / 202 / 203 – monoblok Samsung EHS | pakiety `f1f2_`, najpierw nasłuch (jak w MAGIS PRO / COMBO V2) |
| Jednostka wewnętrzna ↔ kocioł (tylko HYBRID) | **OpenTherm**, zaciski kotła 41 – 44 | „Comunicazione OT con caldaia”; w HYBRID 8 sterownik rozmawia z konwerterem **IU23** po D+ / D- (slave 21), a IU23 z kotłem (issue #11) | pakiety `ot_` jako **bramka**: jednostka wewnętrzna zostaje masterem, hub siedzi pośrodku |
| Jednostka wewnętrzna ↔ urządzenia strefowe (panel strefy, czujnik T / H, Dominus V2) – **D+ / D- / GND, X102** | **Modbus RTU, 9600 8E1**, jednostka wewnętrzna = master | adres panelu strefy **41** (strefa 1) / **42** (strefa 2), czujniki T / H 131 / 132 | hipoteza: ten sam protokół panelu strefy (0x29), który hub emuluje na D+ / D- w MAGIS (pakiety `dd_`) |
| Jednostka wewnętrzna ↔ panel A26 – **T+ / T-, X105** (+Vdc / GND zasilają A26) | **Modbus RTU, 19200 8E1**, **A26 = master**, jednostka wewnętrzna = slave 21 (issues #8, #10) | płyta jednostki wewnętrznej przedstawia się jako MAGIS PRO V2 (*Modello PdC* = Pro 9 V2, oprogramowanie 8.11), w którym T- / T+ to port BMS (9600 8N2) | **tylko nasłuch** (`zone_listen`), bez mastera `tt_` obok; eksperymentalna [bramka szeregowa](#a26-gateway) (1.19.0); [mapa rejestrów](trio-hydro-register-map.pl.md) |
| Płytka interfejsu A22 ↔ płytka główna | Modbus RS485, wewnętrzny | błąd 111 „Errore di comunicazione MODBUS” | nieużywany |

Jednostka wewnętrzna ma też parametr *Definizione impianto → Supervisione impianto = NO / Domin / BMS*. Instrukcje nie
podają mapy rejestrów ani zacisków dla opcji BMS, więc ta droga zostaje otwarta.

## Sprzęt (planowany)

**HYBRID** – jeden AtomS3 Lite z ATOMIC PortABC: bramka OpenTherm między jednostką wewnętrzną a kotłem oraz **dwie
magistrale RS485** – Samsung F1/F2 i magistrala strefowa. To zajmuje wszystkie 8 wolnych GPIO (2 płytki OpenTherm × 2
sygnały + 2 × RS485 po 2), więc 3,3 V dla płytek daje mały stabilizator, a nie GPIO.

| Element | Gdzie |
|---|---|
| [M5Stack AtomS3 Lite](https://docs.m5stack.com/en/core/AtomS3%20Lite) + zasilacz USB-C 5 V | – |
| [M5Stack ATOMIC PortABC](https://botland.com.pl/seria-atom/23346-m5stack-atomic-portabc-extension-base-modul-rozszerzen-unit-do-modulow-deweloperskich-m5atom-m5stack-a130-6972934174567.html) | pod AtomS3 Lite |
| kabel Grove + [złącze śrubowe Grove 4-pin](https://botland.com.pl/grove-konwertery-i-przetworniki/11348-grove-4-pinowe-zlacze-srubowe-5904422340063.html) | **port A** – rozgałęźnik: GND i 5 V idą do płytki Master i do stabilizatora |
| [DIYLess Master OpenTherm Shield](https://diyless.com/product/master-opentherm-shield) | port A (G39 → D2, G38 → D1, GND) → kocioł VICTRIX TERA, zaciski 41 / 44 |
| moduł stabilizatora 3,3 V: dowolny moduł AMS1117-3.3 albo gotowa [Pololu D24V5F3, przetwornica step-down 3,3 V 0,5 A](https://botland.com.pl/przetwornice-step-down/3109-d24v5f3-przetwornica-step-down-33v-05a-pololu-2842-5904422360115.html) (VIN / GND / VOUT) | IN ← 5 V z portu A, GND wspólna, **OUT → 3V3 obu płytek** |
| [DIYLess Slave OpenTherm Shield](https://diyless.com/product/slave-opentherm-shield) | **port C** (G6 → D6, G5 → D7, GND, 5 V) → wyjście OpenTherm jednostki wewnętrznej (przewody, które szły do kotła) |
| [przewody Grove → Dupont, 4-pin, żeńskie / męskie 2,54 mm](https://botland.com.pl/przewody-polaczeniowe-grove/21690-grove-zestaw-5-przewodow-4-pin-2mm-przewody-zenskiemeskie-254mm-20cm-6972934173751.html) | port C → płytka Slave; luźne przewody ze złącza śrubowego do płytki Master i stabilizatora |
| [M5Stack Isolated RS485 Unit](https://botland.com.pl/moduly-unit-moduly-komunikacyjne/19118-izolowany-modul-nadawczo-odbiorczy-rs485-modul-rozszerzen-unit-do-modulow-deweloperskich-m5stack-5904422363673.html) nr 1 | **port B** (RX G8, TX G7) → F1 / F2, nasłuch równolegle |
| [M5Stack Isolated RS485 Unit](https://botland.com.pl/moduly-unit-moduly-komunikacyjne/19118-izolowany-modul-nadawczo-odbiorczy-rs485-modul-rozszerzen-unit-do-modulow-deweloperskich-m5stack-5904422363673.html) nr 2 | gniazdo **Grove AtomS3** przy USB-C (RX G1, TX G2) → magistrala strefowa (Modbus 9600 8E1), **rezystor 120 Ω między A i B** (jak na D+/D- w MAGIS) |

![TRIO HYDRO HYBRID: bramka OpenTherm, F1/F2 i magistrala strefowa na jednym AtomS3 Lite z PortABC](images/trio-hydro-hybrid-wiring.png)

Jednostka wewnętrzna TRIO HYDRO jest masterem OpenTherm wobec kotła, hub siedzi pośrodku. Ma własne zasilanie
z sieci, więc płytka Slave nie musi jej zasilać. Pakietu `ot_3v3_supply` tu **nie** używasz – G1 zajmuje magistrala
strefowa, a 3,3 V daje stabilizator. Płytki i piny: [Kotły OpenTherm](opentherm-hub.pl.md#sprzęt).

**ELECTRIC** (bez kotła) – bez OpenTherm, więc bez płytek i stabilizatora: AtomS3 Lite z PortABC i trzy moduły
M5Stack Isolated RS485 Unit na kablach Grove, porty jak w hubie MAGIS PRO / COMBO V2 – **port A** magistrala strefowa
(RX G39, TX G38, 120 Ω między A i B), **port B** F1/F2 (RX G8, TX G7), **port C** magistrala panelu A26 T+ / T- (X105, tylko RX G6, tylko nasłuch, bez rezystora; `zone_listen` 19200 8E1). Samo F1/F2 potrzebuje tylko gniazda Grove AtomS3, bez
PortABC.

<img src="images/trio-hydro-electric-wiring.svg" alt="TRIO HYDRO ELECTRIC: hub na magistrali strefowej, F1/F2 i magistrali A26" width="100%">

## Konfiguracja

| Wersja | Plik konfiguracji |
|---|---|
| **Pierwszy test** – tylko F1/F2, tylko nasłuch, bez PortABC (ELECTRIC i HYBRID) | [`examples/immergas-trio-hydro-f1f2-listen.yaml`](../examples/immergas-trio-hydro-f1f2-listen.yaml) ([otwórz na GitHubie](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/blob/main/examples/immergas-trio-hydro-f1f2-listen.yaml) · [pobierz (raw)](https://raw.githubusercontent.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/main/examples/immergas-trio-hydro-f1f2-listen.yaml)) |
| **Magistrala panelu A26 (T+ / T-), tylko nasłuch** – PortABC, moduł RS485 na porcie C, bez pinu TX (19200 8E1; dla D+ / D- ustaw `zl_baud_rate: "9600"`) | [`examples/immergas-trio-hydro-zone-listen.yaml`](../examples/immergas-trio-hydro-zone-listen.yaml) ([otwórz na GitHubie](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/blob/main/examples/immergas-trio-hydro-zone-listen.yaml) · [pobierz (raw)](https://raw.githubusercontent.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/main/examples/immergas-trio-hydro-zone-listen.yaml)) |
| **Bramka A26 (T+ / T-), eksperymentalna** – **drugi** AtomS3 Lite + PortABC, dwa moduły RS485 szeregowo (port C → A26, port B → sterownik), tylko odczyt | [`examples/immergas-trio-hydro-a26-gateway.yaml`](../examples/immergas-trio-hydro-a26-gateway.yaml) ([otwórz na GitHubie](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/blob/main/examples/immergas-trio-hydro-a26-gateway.yaml) · [pobierz (raw)](https://raw.githubusercontent.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/main/examples/immergas-trio-hydro-a26-gateway.yaml)) |
| **HYBRID** – bramka OpenTherm + F1/F2 + magistrala strefowa | [`examples/immergas-trio-hydro.yaml`](../examples/immergas-trio-hydro.yaml) ([otwórz na GitHubie](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/blob/main/examples/immergas-trio-hydro.yaml) · [pobierz (raw)](https://raw.githubusercontent.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/main/examples/immergas-trio-hydro.yaml)) |
| **ELECTRIC** – F1/F2 + magistrala strefowa | [`examples/immergas-trio-hydro-electric.yaml`](../examples/immergas-trio-hydro-electric.yaml) ([otwórz na GitHubie](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/blob/main/examples/immergas-trio-hydro-electric.yaml) · [pobierz (raw)](https://raw.githubusercontent.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/main/examples/immergas-trio-hydro-electric.yaml)) |

Piny zgadzają się ze schematami wyżej. Wszystko startuje **biernie** poza bramką OpenTherm (przekazuje ramki jednostki
wewnętrznej do kotła): F1/F2 z `f1f2_transmit: "false"` (tylko nasłuch), a przełączniki emulacji magistrali
strefowej wyłączone – hub tylko słucha. Pakietu `ot_3v3_supply` nie ma (3,3 V daje stabilizator).

1. Skopiuj plik do folderu ESPHome i dodaj sekrety, których używa, do `secrets.yaml`: `wifi_ssid`, `wifi_password`,
   `immergas_trio_api_key`, `immergas_trio_ota_password`.
2. Wgraj (pierwszy raz przez USB) i dodaj urządzenie w Home Assistant.
3. Sprawdź połączenie OpenTherm z kotłem i z jednostką wewnętrzną (HYBRID) oraz sniffery F1/F2 i magistrali
   strefowej w diagnostyce – potem nagraj logi ([Zbieranie logów](collecting-logs.pl.md)).

## F1 / F2 w TRIO HYDRO – pierwsze wyniki

Pierwszy test przeszedł na **TRIO HYDRO HYBRID 8** (tylko nasłuch, listopad 2026,
[issue #8](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/issues/8)). Strona Samsunga dekoduje się jak
w MAGIS, z tymi różnicami (szczegóły w [mapie PDU F1/F2](ff-nasa-pdu-map.pl.md#trio-hydro-hybrid-8)):

- Jednostka wewnętrzna ma adres **`20.00.00`** – przykłady TRIO ustawiają `f1f2_indoor_address: "20.00.00"` (z domyślnym
  dla MAGIS 20.00.01 większość wartości jednostki wewnętrznej zostaje pusta).
- Przykłady ładują dwa pakiety TRIO: **`f1f2_trio`** (czujniki wody jednostki zewnętrznej co ~11 s i szybsza delta T,
  zapotrzebowanie Thermo, rzeczywisty tryb pracy, limity temperatur) oraz **`f1f2_fsv_passive`** (FSV, które TRIO
  rozgłasza, odczytywane bez wysyłania czegokolwiek).
- **CWU, pompą i zaworem 3-drogowym steruje elektronika Immergasa:** encje CWU / pompy / zaworu Samsunga zostają na 0
  w trybie CWU. Cykl CWU widać na F1 / F2 tylko po celu wody (`0x4247`) rosnącym do nastawy CWU.
- **Płytka Samsung MIM** (mała płytka z 2-cyfrowym wyświetlaczem): w MAGIS przy przełączniku obrotowym na 0 na F1 / F2
  było cicho, ruszyło dopiero na 1 (adres jednostki wewnętrznej 20.00.01, czytany tylko przy włączeniu zasilania).
  TRIO z issue #8 nadaje pod 20.00.00 z przełącznikiem na 0. Jeśli na F1 / F2 jest cisza i świeci tylko czerwona dioda, sprawdź przełącznik.
- **Prąd jednostki zewnętrznej** (`0x8217`) to prąd sprężarki, ok. połowa prądu z sieci; wartości mocy to sumy minutowe,
  ok. 50 s za licznikiem.
- **Tryb cichy i ograniczenie mocy pompy (A26) to dwie funkcje:** tryb cichy = `0x4046` (*Tryb cichy*, od 1.13.0), limit
  58 → 36 Hz. Ograniczenie mocy = `0x428D` z procentem, limit = 58 Hz × %; A26 wysyła co najmniej 30 % i w krokach co
  10 %, a zmiana dociera na F1 / F2 do ~3 min później. W TRIO nazwy encji z MAGIS znaczą: *Funkcja nocna U11
  (aktywna)* = ograniczenie mocy działa, *Nocny limit wydajności* = jego procent, *Limit nocny sprężarki
  (U11)* = ograniczenie mocy włączone (także przy 100 %).
- **Aktywne odczyty (grudzień 2026, 532 zapytania READ, jedno powtórzenie, bez błędów):** przepływ, moc / energia
  cieplna, pompa, czujnik przepływu i liczniki godzin pracy odpowiadają „niedostępne” albo stałą, jak w MAGIS; prawdziwy
  jest tylko `0x8414` (energia elektryczna). Żaden FSV nie zmienia się, cokolwiek ustawić na A26 (ΔT pompy 5 → 6 °C
  zostawiło FSV 4052 na 5,0), 15 FSV odpowiada „niedostępne”. Aktywna nastawa wody to `0x4247` (`0x4202` idzie za
  nią), nie `0x4201`.
- **Moc pompy ciepła na A26** (1.14.0, kandydat): *Moc pompy ciepła (wzór A26, kandydat)* w `f1f2_trio` =
  floor((f − 10) × 100 / 48) z częstotliwości sprężarki – zgadzało się 12 / 39 / 54 % przy 16 / 29 / 36 Hz.
- **Opcjonalny pakiet `f1f2_trio_fsv`** (1.14.0, wysyła READ – potrzebuje `f1f2_transmit: "true"` oraz przełączników
  Połączenie NASA + Emuluj panel EHS): FSV 4013, 4051–4053, 5051 i 5011–5019 (1.15.0; 1061–1064 odpowiadają „niedostępne”), a do tego *FSV info*:
  czyta dowolny FSV po numerze przez `0x4612` (wartość, zakres i typ do logu i do *FSV info - ostatnia odpowiedź*).
  Nie razem z `f1f2_fsv`; razem z `f1f2_fsv_passive` można.
- **Tester PDU** (1.15.0, pakiet `f1f2_pdu_tester`): odczyt dowolnej wiadomości NASA po numerze hex z Home Assistanta
  (jedn. wewnętrzna, zewnętrzna albo własny adres, opcjonalne dane) – bez zmiany YAML i wgrywania przy każdym teście.
  Tylko odczyt.
- **Temperatury wody z jednostki zewnętrznej** (1.16.0): domyślne są `0x82E0` / `0x82DF` / `0x82DE` i *Różnica
  temperatur zasilania i powrotu (czujniki jedn. zewn.)*, bo odświeżają się co ~11 s. Wewnętrzne `0x4238` / `0x4204` /
  `0x4236` / `0x4205` mają te same wartości co ~40 s i są domyślnie ukryte, razem z różnicą z czujników wewnętrznych.
  **Zależy od jednostki zewnętrznej:** w TRIO PACK ELECTRIC 9 z AUDAX PRO 9 V2 jednostka zewnętrzna wysyła
  `0x82DE` / `0x82DF` / `0x82E0` jako 65036 (brak czujnika), tak jak w MAGIS (issue #12). Jeśli *Outdoor Unit Water
  In / Out* zostają nieznane, włącz czujniki wewnętrzne i różnicę z czujników wewnętrznych (usuń nadpisania
  `disabled_by_default` w swoim YAML-u) i ukryj zewnętrzne.
- **Domyślnie ukryta** (1.15.0): *Pompa wody* (`0x4089`, w TRIO stoi na 0).
- Istniejące encje w Home Assistancie zachowują swój stan (włączona / wyłączona): zmienisz go w Ustawienia → Urządzenia.

<a id="iu23"></a>

## Kocioł gazowy przez IU23, tylko nasłuch (HYBRID)

Pakiet **`trio_iu23`** (1.17.0, nazwy i nastawa CO 1.18.0, [issue #11](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/issues/11)). W HYBRID 8 sterownik rozmawia z kotłem przez interfejs **IU23** na D+ / D-
(slave 21). Hub i tak tam słucha, więc odczyta kocioł bez bramki OpenTherm, dodatkowego sprzętu i bez wysyłania
czegokolwiek. Mapę potwierdził tester na HYBRID 8 z VICTRIX TERA 24 Plus V2 (cykle CO i CWU, menu diagnostyczne kotła,
tryby A26, aktywny skan tylko do odczytu).

| Encje | Status |
|---|---|
| zasilanie, powrót, delta T, temperatura zasobnika CWU, modulacja palnika, żądana temperatura zasilania (= d1.7), żądana nastawa CWU, palnik / ogrzewanie / CWU aktywne, ogrzewanie / CWU włączone, limity nastaw CO / CWU, połączenie | potwierdzone |
| chłodzenie włączone | potwierdzone, domyślnie wyłączone |
| usterka kotła, rejestr 17 (może kod usterki) | kandydaci |
| temperatura zewnętrzna, CO2 aktywne, diagnostyka | kandydaci, domyślnie wyłączone |

- Nie ma własnego UART: załaduj go obok pakietu, który słucha na D+ / D-, i ustaw `iu_uart_id`: `dd_uart` (domyślnie,
  pakiety `dd_`) albo `zl_uart` (`zone_listen` na D+ / D-). Nie na magistrali A26, tam slave 21 to inne urządzenie.
- Nazwy: dodaj jeden plik `packages/lang/iu_xx.yaml`. Przykład HYBRID ładuje oba; w przykładach ELECTRIC i zone-listen są
  zakomentowane, z opisem, kiedy ich użyć.
- Nastawy *żądane* to to, co sterownik wysyła do kotła, a nie ustawienia A26. *Żądana nastawa CWU*: 10 °C w spoczynku,
  nastawa A26 + 3 °C na starcie CWU, potem nastawa A26.
- *Włączone* (cewki 1–3, zapisuje sterownik: zima = ogrzewanie + CWU, lato = CWU, + chłodzenie) to nie to samo co
  *aktywne* (cewki 50–52, stan kotła). CWU zostaje włączona bez względu na wybrane źródło CWU.
- *Modulacja palnika* spoza 0–100 % (pojawia się po dużych zmianach mocy) nie jest publikowana: zostaje ostatnia poprawna
  wartość, 0 % przy wyłączonym palniku. Surowa wartość trafia do logu DEBUG.
- Każdy rejestr i cewka bez encji trafia do logu (tag `iu23`) przy każdej zmianie. Wszystkie wartości:
  [mapa rejestrów](trio-hydro-register-map.pl.md#iu23).
- 1.18.0 zmieniła nazwy większości encji (np. *Płomień* → *Palnik pracuje*), więc Home Assistant tworzy je od nowa.
- Karty nie korzystają z tych encji.

<a id="a26-gateway"></a>

## Bramka A26, eksperymentalna (1.19.0)

Pakiet **`trio_a26_gateway`** z komponentem **`trio_gateway`** ([issue #10](https://github.com/jotuera/immergas-modbus-bms-nasa-opentherm-hub/issues/10)). Nasłuch widzi większość wartości tylko wtedy,
gdy ich menu na A26 jest otwarte. Bramka jest wpięta **szeregowo** w T+ / T- i może sama o nie zapytać sterownik.

```
A26 ── T+ / T- ── moduł RS485 (port C) ─ AtomS3 Lite ─ moduł RS485 (port B) ── T+ / T- ── sterownik (X105)
```

- **Osobne urządzenie:** drugi AtomS3 Lite + ATOMIC PortABC + dwa M5Stack Isolated RS485 Unit, własne zasilanie USB.
  ESP32-S3 ma trzy UART-y; w hubie HYBRID wszystkie są zajęte. Ten hub zostaje bez zmian.
- **Podłączenie:** przetnij T+ / T- między A26 a X105. Strona A26 do modułu na porcie C (TX G5 / RX G6), strona sterownika
  do modułu na porcie B (TX G7 / RX G8), na obu T- → A i T+ → B, bez rezystora. **+Vdc / GND panelu A26 zostają
  połączone bezpośrednio**, bramka nie zasila A26.
- **Przekazywanie:** A26 zostaje masterem. Każda ramka jest odbierana w całości i wysyłana dalej bez zmian, w obu
  kierunkach (opóźnienie ok. jednej długości ramki: ~5 ms zapytanie, do ~25 ms długa odpowiedź). Ramki z błędnym CRC też
  idą dalej i są liczone. Jeśli moduł słyszy własne nadawanie, echo jest odrzucane.
- **Read extra blocks** (przełącznik, domyślnie **wyłączony**): najwyżej **jeden** odczyt FC03 po każdej transakcji A26,
  40 ms po jej końcu, w ~300 ms ciszy, i żadnego, gdy A26 milczy. Ramka A26, która przyjdzie w trakcie takiego odczytu,
  czeka na jego koniec (*Delayed A26 frames*, *Max. added delay*). Blok odrzucony przez sterownik (wyjątek) nie jest
  pytany ponownie do restartu. Bloki są w pakiecie (2000–2016, 2090–2095, 2100, 3000–3006, 3016–3020, 3027–3034,
  4551–4568, 4591).
- **Brak ścieżki zapisu:** komponent umie zbudować tylko zapytanie FC03. Zapisy samego A26 przechodzą i trafiają do logu
  (`WRITE`).
- **Log i tabela rejestrów** jak w `zone_listen` (tag `tg`): `POLL`, `NEW`, `CHG`, `WRITE`, `EXC`, *Dump register table*;
  *Log raw frames* pokazuje każdą ramkę z kierunkiem (`A26 >`, `UNIT<`, `GW  >`, `GW  <`) na poziomie DEBUG.
- **Diagnostyka:** ramki A26 / sterownika, błędy CRC, *Controller response time* (koniec zapytania → cała odpowiedź,
  mierzone na urządzeniu), odczyty bramki OK / nieudane, liczba rejestrów, *A26 active*, *Controller answering*.
- **Na razie bez encji z wartościami.** Sensory template mogą czytać tabelę: `id(tg_gateway).value(3000, 0.1, true)`
  (rejestr, skala, ze znakiem; `NAN`, gdy jeszcze nie widziany). Encje dla znanych rejestrów będą w kolejnym wydaniu.

> ⚠️ Gdy bramka jest wyłączona, restartuje się albo jest aktualizowana, **A26 jest odcięty od sterownika** i pokazuje
> błąd komunikacji. Zrób podłączenie tak, żeby łatwo wrócić do bezpośredniego (np. listwa, na której obie pary T+ / T-
> da się znów połączyć) i aktualizuj bramkę wtedy, gdy ogrzewanie może poczekać minutę.

Pierwszy test: wgraj z wyłączonym *Read extra blocks*. *A26 frames* i *Controller frames* rosną w tym samym tempie,
*CRC errors* zostaje 0, A26 działa jak wcześniej → wtedy włącz *Read extra blocks* i obserwuj *Gateway reads failed* oraz
*Max. added delay*.

## Co zrobiłby tester

1. **Najpierw część elektryczna, tylko odczyt.** Moduł RS485 na F1 / F2 równolegle (tylko słucha), jak w
   [MAGIS PRO / COMBO V2](magis-pro-combo-v2.pl.md#podłączenie). Sprężarka, obieg chłodniczy, odszranianie,
   temperatury zasilania i zewnętrzna, moc – i surowy log tego, co wysyła jednostka zewnętrzna Samsung.
   Konfiguracja: plik *Pierwszy test* powyżej; niczego nie nadaje na magistralę.
2. **HYBRID: bramka OpenTherm** między jednostką wewnętrzną a VICTRIX TERA 24 PLUS (zobacz
   [Kotły OpenTherm](opentherm-hub.pl.md#dwa-tryby)): o co jednostka wewnętrzna prosi kocioł, płomień, modulacja, błędy.
3. **Magistrala A26 i magistrala strefowa, tylko nagrywanie.** Log ruchu Modbus na T+ / T- (jednostka wewnętrzna ↔
   A26) i na D+ / D- (panel strefy, Dominus), żeby sprawdzić, czy zgadzają się z mapami BMS i panelu strefy MAGIS.
   Konfiguracja: *Magistrala panelu A26 (T+ / T-), tylko nasłuch* powyżej – pakiet `zone_listen`, UART nie ma pinu
   TX. Znajduje ramki po CRC Modbus i loguje każde odpytanie raz (`POLL`), każdy zapis (`WRITE`) i każdą zmianę
   rejestru (`CHG`) z adresem urządzenia.
   - T+ / T- w TRIO: 19200 8E1, jednostka wewnętrzna odpowiada jako slave 21 (domyślnie w przykładzie); D+ / D-:
     `zl_baud_rate: "9600"`.
   - *Valid frames* rośnie, a *Junk bytes* stoi blisko 0 = ustawienia są dobre. Jeśli nie, zamień A / B, potem
     spróbuj drugiej prędkości, potem `zl_parity: NONE`.
   - Zostaw go na ~30 min bez dotykania, naciśnij *Dump register table*, potem zmieniaj na A26 jedną rzecz naraz i
     zapisuj godzinę.
   - Płytka z pinem kierunku (DE / RE), np. Waveshare ESP32-S3-RS485-CAN (GPIO21): trzymaj ten pin **w stanie niskim od
     startu**. Niepodłączony może sprawić, że płytka nadaje i zakłóca magistralę. M5Stack Isolated RS485 Unit go nie ma.
   - Co już wiadomo: [mapa rejestrów TRIO HYDRO](trio-hydro-register-map.pl.md).
   - F1 / F2 już na porcie B tego samego AtomS3: dodaj `packages/zone_listen.yaml` do tamtej konfiguracji.

Co nagrać: [Zbieranie logów](collecting-logs.pl.md).

> ⚠️ Magistrale są wewnątrz urządzeń i łączą się z elektroniką zasilaną z sieci. Przed otwarciem odłącz zasilanie,
> a podłączenie zostaw osobie z uprawnieniami. Podłączenie sprzętu innej firmy może wpłynąć na gwarancję.
