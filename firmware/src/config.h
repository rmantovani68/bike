#pragma once
// ---- Collegamenti (vedi schema/schema_collegamenti.svg) ----
#define PIN_PEDALE   27   // CN1: contatto reed verso GND
#define PIN_ECG      35   // P3 : battito, da OUT della schedina originale o da OUTPUT dell'AD8232 (solo ingresso, ADC1)
#define PIN_AUDIO    26   // connettore altoparlante P4 (facoltativo)
#define PIN_BOOT      0   // tasto BOOT: tenuto 2 s calibra il touch
#define PIN_LED_R     4
#define PIN_LED_G    16
#define PIN_LED_B    17
#define PIN_SD_CS     5
#define PIN_SD_SCK   18
#define PIN_SD_MISO  19
#define PIN_SD_MOSI  23

// ---- Comportamento ----
#define ANTIRIMBALZO_US   25000   // impulsi piu' vicini di cosi' = rimbalzo del reed
#define ATTENUA_MS       120000   // schermo attenuato dopo 2 min senza attivita'
#define SPEGNI_MS        600000   // sospensione dopo 10 min (si risveglia pedalando)
