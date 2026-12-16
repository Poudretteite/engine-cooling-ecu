# Wymagania

## Założenia

- Czujnik jest uproszczony do liniowego: 500 mV = −40 °C, 2500 mV = 160 °C, czyli 10 mV na 1 °C.
- Wejście czujnika ma pull-up: przerwany przewód daje ok. 3300 mV, a zwarcie do masy ok. 0 mV.
- Temperatura jest liczona w 0,1 °C na liczbach całkowitych (`1050` = 105,0 °C).

## Pomiar

| ID | Wymaganie |
|---|---|
| REQ-001 | Sterownik wykonuje pomiar i obliczenia co 10 ms. |
| REQ-002 | Napięcie 500–2500 mV jest przeliczane liniowo na −40…160 °C. Wartości spoza zakresu są ograniczane do jego granic. |
| REQ-003 | Temperatura jest średnią z 8 ostatnich poprawnych próbek. |

## Diagnostyka czujnika

| ID | Wymaganie |
|---|---|
| REQ-010 | Napięcie < 200 mV nieprzerwanie przez 500 ms ustawia `DTC_SENSOR_SHORT`. |
| REQ-011 | Napięcie > 3000 mV nieprzerwanie przez 500 ms ustawia `DTC_SENSOR_OPEN`. |
| REQ-012 | Przed potwierdzeniem usterki błędne próbki są pomijane i obowiązuje ostatnia poprawna temperatura. |
| REQ-013 | Po potwierdzeniu usterki sterownik przechodzi w stan `SENSOR_FAULT`, a wentylator pracuje na 100%. |
| REQ-014 | Po 2000 ms poprawnego sygnału sterownik wraca do normalnej pracy. DTC pozostaje zapisany.|
| REQ-015 | DTC można skasować dopiero, gdy żadna usterka czujnika nie jest aktywna. |

## Wentylator

| ID | Wymaganie |
|---|---|
| REQ-020 | Wentylator włącza się powyżej 85 °C, a wyłącza poniżej 80 °C. |
| REQ-021 | Moc pracującego wentylatora rośnie liniowo od 0% przy 85 °C do 100% przy 105 °C, ale nie spada poniżej 20%. |
| REQ-022 | Po starcie, do zebrania 8 poprawnych próbek, wentylator pracuje na 100%. |

## Stany

| ID | Z | Do | Warunek (nieprzerwanie przez 500 ms) |
|---|---|---|---|
| REQ-030 | NORMAL | WARNING | temperatura > 105 °C |
| REQ-031 | WARNING | OVERHEAT | temperatura > 115 °C |
| REQ-032 | OVERHEAT | WARNING | temperatura < 110 °C |
| REQ-033 | WARNING | NORMAL | temperatura < 100 °C |

REQ-034: w stanie OVERHEAT wentylator zawsze pracuje na 100%.

## Komunikacja

| ID | Wymaganie |
|---|---|
| REQ-040 | Ramka statusu CAN o ID `0x200` jest wysyłana co 100 ms. |
| REQ-041 | Ramka `0x201` z pierwszym bajtem `0x01` kasuje zapisane DTC (zgodnie z REQ-015). |
| REQ-042 | Konsola UART obsługuje polecenia `status`, `dtc` i `clear`. |

Ramka `0x200`, 6 bajtów:

| Bajt | Zawartość |
|---|---|
| 0 | stan: 0 NORMAL, 1 WARNING, 2 OVERHEAT, 3 SENSOR_FAULT |
| 1–2 | temperatura w 0,1 °C, `int16`, starszy bajt pierwszy; `0x7FFF` = brak poprawnej |
| 3 | moc wentylatora 0–100% |
| 4 | zapisane DTC: bit 0 SHORT, bit 1 OPEN |
| 5 | licznik 0–15 zwiększany z każdą ramką, żeby odbiorca wykrył zawieszony sterownik |

## Jakość kodu

| ID | Wymaganie |
|---|---|
| REQ-050 | `core` używa sprzętu wyłącznie przez `hal/hal.h`. |
| REQ-051 | Kod nie używa dynamicznej alokacji pamięci ani rekurencji. |
| REQ-052 | Kod kompiluje się bez ostrzeżeń i przechodzi analizę cppcheck. |


