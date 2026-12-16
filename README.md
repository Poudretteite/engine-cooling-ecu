# Engine Cooling ECU

Sterownik chłodzenia silnika w C11. Czyta czujnik temperatury, steruje wentylatorem,
wykrywa awarię czujnika i raportuje stan po CAN i UART.

Ten sam kod sterujący działa w trzech miejscach:

1. w **testach jednostkowych** na PC,
2. w **symulacji SIL** (software-in-the-loop) na PC, sterowanej plikiem ze scenariuszem,
3. na **ESP32** z FreeRTOS, w symulatorze Wokwi.

Projekt powstał bez fizycznej płytki.

## Jak to działa

Co 10 ms sterownik wykonuje cztery kroki:

1. **Diagnostyka** – czy napięcie z czujnika oznacza zwarcie albo przerwany przewód?
2. **Pomiar** – przeliczenie napięcia na temperaturę i średnia z 8 próbek.
3. **Stan** – `NORMAL`, `WARNING`, `OVERHEAT` albo `SENSOR_FAULT`.
4. **Wentylator** – moc 0–100%.

Główne zasady:

- **Fail-safe:** gdy temperatura nie jest znana, wentylator pracuje na 100%.
- **Potwierdzanie:** usterka lub zmiana stanu musi trwać 500 ms, więc krótkie zakłócenie niczego nie zmienia.
- **Histereza:** próg włączenia jest wyższy niż próg wyłączenia, więc wentylator i stany nie przełączają się w kółko.

## Architektura

```
 tests/            sil/              firmware/
 testy (Unity)     symulacja na PC   ESP32 + FreeRTOS
     │                 │                 │
     └─────────────────┼─────────────────┘
                       ▼
 core/   can_comm   console
              └──┬──┘
              cooling              pętla sterowania
     ┌───────┬───┴─────┬──────────────┐
 sensor_diag temperature cooling_state fan
                       │
                       ▼
 hal/hal.h             interfejs do sprzętu
```

`core` zna sprzęt tylko przez pięć funkcji z [hal/hal.h](hal/hal.h). Każde środowisko ma własną
implementację, wybieraną przy linkowaniu:

| Implementacja | Czas | Czujnik | Wentylator | CAN |
|---|---|---|---|---|
| [tests/fakes/hal_fake.c](tests/fakes/hal_fake.c) | ustawia test | ustawia test | zmienna | ostatnia ramka i kolejka |
| [sil/hal_sil.c](sil/hal_sil.c) | symulowany | model silnika | zmienna | wydruk w formacie `candump` |
| [firmware/hal_esp32.c](firmware/hal_esp32.c) | `esp_timer` | ADC | PWM 25 kHz | log na UART |

| Katalog | Zawartość |
|---|---|
| `core/` | logika sterowania, niezależna od sprzętu |
| `hal/` | interfejs do sprzętu |
| `tests/` | testy jednostkowe i integracyjne |
| `sil/` | symulator i scenariusze |
| `firmware/` | program i schemat dla ESP32 |
| `docs/` | wymagania |
| `docker/` | obraz z narzędziami |
| `third_party/` | Unity 2.6.1 (licencja MIT), bez zmian |

## Uruchomienie na PC

### Windows z Dockerem

Raz, z głównego katalogu repozytorium:

```
docker build -t embedded-tools docker
```

Potem:

| Polecenie | Co robi |
|---|---|
| `run.cmd test` | buduje projekt i uruchamia wszystkie testy |
| `run.cmd lint` | analiza statyczna (cppcheck) |
| `run.cmd sim overheat` | przebieg scenariusza w tabeli |
| `run.cmd can overheat` | ten sam scenariusz jako ramki CAN |

Kontener działa bez dostępu do sieci, a kod źródłowy widzi tylko do odczytu.

### Linux

Potrzebne są `gcc`, `cmake` i `make`.

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/sil/sil sil/scenarios/overheat.txt
```

### Środowisko

Sprawdzone w obrazie z [docker/Dockerfile](docker/Dockerfile): Debian 13, GCC 14.2, CMake 3.31,
Cppcheck 2.17. Dla ESP32: ESP-IDF 5.3.4 z GCC 13.2, w przeglądarkowej wersji Wokwi.

## Symulacja SIL

Scenariusz to plik tekstowy ze zdarzeniami i oczekiwanymi wynikami:

```
2000   sensor open
2400   expect state NORMAL        # REQ-011: not confirmed yet
3000   expect state SENSOR_FAULT  # REQ-013
3000   expect fan 100
```

Wynik `run.cmd sim overheat` (wybrane wiersze):

```
 time s  engine  measured  state         fan  DTC
   7.00    95.0      95.0  NORMAL         50  0x00
   9.56   107.8     107.6  WARNING       100  0x00
  12.56   117.8     117.6  OVERHEAT      100  0x00
  16.55   107.3     107.4  WARNING       100  0x00
  19.46    97.0      97.2  NORMAL         61  0x00
```

Niespełnione oczekiwanie daje kod wyjścia 1, dlatego każdy scenariusz jest też testem.
Format pliku opisuje [sil/scenario.h](sil/scenario.h).

## ESP32 w Wokwi

| Element na schemacie | Pin | Rola |
|---|---|---|
| suwak | GPIO34 (ADC) | czujnik temperatury; skrajne położenia to zwarcie i przerwa |
| dioda | GPIO18 (PWM) | wentylator |
| przycisk | GPIO4 (przerwanie) | tester serwisowy: wysyła ramkę kasującą DTC |

| Zadanie FreeRTOS | Priorytet | Rola |
|---|---|---|
| `control` | 5 | co 10 ms: cała pętla sterowania i CAN |
| `can_log` | 2 | wypisuje ramki, których treść się zmieniła |
| `console` | 1 | polecenia `status`, `dtc`, `clear` |

`control` i `console` używają wspólnego stanu `core`, więc chroni go mutex. Ramki i przerwanie
przechodzą przez kolejki, a wypisywanie ma niski priorytet i nie opóźnia sterowania.

Uruchomienie:

1. `run.cmd wokwi` zbiera potrzebne pliki w `build\wokwi`.
2. Otwórz <https://wokwi.com/projects/new/esp-idf-esp32>.
3. Z menu przy zakładkach wybierz **Upload file(s)…** i wskaż wszystkie pliki z `build\wokwi`.
4. Wokwi nie nadpisuje `main.c` i `diagram.json`, więc ich treść trzeba wkleić ręcznie.
5. Uruchom symulację i przesuń suwak albo wpisz `status` w konsoli.

## Wymagania i testy

Pełna treść wymagań i format ramek: [docs/requirements.md](docs/requirements.md).

| Wymagania | Temat | Sprawdzane przez |
|---|---|---|
| REQ-001 | okres 10 ms | `vTaskDelayUntil` w firmware; bez testu automatycznego |
| REQ-002, 003 | pomiar i filtr | `test_temperature` |
| REQ-010 – 015 | diagnostyka czujnika | `test_sensor_diag`, `test_cooling`, scenariusze `sensor_open` i `sensor_glitch` |
| REQ-020 – 022 | wentylator | `test_fan`, `test_cooling`, scenariusz `overheat` |
| REQ-030 – 034 | stany | `test_cooling_state`, `test_cooling`, scenariusz `overheat` |
| REQ-040, 041 | CAN | `test_can_comm`, scenariusz `sensor_open` |
| REQ-042 | konsola UART | `test_console` |
| REQ-050 | niezależność od sprzętu | `core` buduje się z trzema różnymi HAL |
| REQ-051 | brak alokacji i rekurencji w `core` | przegląd kodu; firmware tworzy zadania i kolejki FreeRTOS raz, przy starcie |
| REQ-052 | jakość | `-Wall -Wextra -Wpedantic -Wconversion -Werror`, cppcheck |

Razem: 63 testy jednostkowe i integracyjne oraz 3 scenariusze SIL. Firmware sprawdzono ręcznie
w Wokwi: wszystkie stany, obie usterki czujnika, kasowanie DTC i polecenia konsoli.

## Ograniczenia

- **CAN jest na poziomie ramek.** Zawartość, okres i obsługa komend są przetestowane, ale ramki trafiają do logu. Nie ma kontrolera CAN ani transceivera.
- **Model silnika jest otwarty.** Temperatura wynika ze scenariusza, a wentylator jej nie obniża.
- **ADC bez kalibracji.** W symulatorze wystarcza proste przeliczenie, prawdziwy ESP32 wymaga kalibracji.
- **DTC są w pamięci RAM.** Znikają po wyłączeniu zasilania.
- **Diagnostyka wykrywa tylko napięcie spoza zakresu.** Nie zauważy czujnika, który podaje wiarygodną, ale błędną wartość.
