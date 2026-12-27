# Computer da spinning con ESP32

Sostituisce il computer guasto di una spin bike: firmware, schemi elettrici e pezzi 3D per montare un display ESP32 nel case originale.
Rispondi all'utente in **italiano**. Codice, commenti e interfaccia sono in italiano (nell'interfaccia niente lettere accentate).
Istruzioni per l'utente: `LEGGIMI.md`. Aggiornalo quando cambiano collegamenti, montaggio o schermate.

## Stato (27 dicembre 2026)

Il firmware compila e supera le prove al PC. **Nulla è ancora stato provato sulla scheda vera né stampato**: non darlo per funzionante.

In attesa di risultati dall'utente:
- **Filo verde del +** sulla scheda vecchia: in foto non si capisce se è ancora saldato.
- **Schedina battito originale:** forma del segnale OUT sconosciuta. Si verifica in Impostazioni → Prova sensori. Finché non si sa, l'AD8232 non va comprato.
- **Dima 3D:** da stampare per prima. Mancano altezza delle colonnine, spessore del frontale e profondità libera.
- **Tastiera originale RESET/MODE/SET** (touch resistivo, 4 fili): l'utente deve misurarla. **Non modificare firmware o schema per i tasti prima di avere le misure.**

## Cartelle

| Percorso | Contenuto |
|---|---|
| `firmware/src/` | `main.cpp` hardware e task; `ui.*` schermate; `battito.h` onda AD8232; `impulsi.h` schedina originale; `cadenza.h` pedalata; `allenamento.h` profili, programmi, calorie; `archivio.h` salvataggi e CSV; `config.h` piedini |
| `firmware/test_pc/` | prove della logica e simulatore delle schermate |
| `schema/` | SVG e PNG **generati** da `genera_*.py`: modifica gli script, non gli SVG |
| `mascherina/` | pezzi per il case originale (STL e STEP) |
| `schermate/` | immagini prodotte dal simulatore |
| `case/` | primo case completo, **superato**: non aggiornarlo e non proporlo |

## Comandi (dalla radice del progetto)

```bash
# prove della logica: devono dare "0 fallite"
g++ -std=c++17 -O2 -Ifirmware/src firmware/test_pc/test_logica.cpp -o /tmp/t && /tmp/t
# compilazione; aggiungi "-t upload" per caricare
pio run -d firmware -e cyd
# schermate in PNG: deve dare "0 errori"
firmware/test_pc/simula.sh /tmp/spin_sim
# schemi: gli script scrivono in schema/, quindi vanno lanciati da qui
python3 schema/genera_collegamenti.py && convert schema/schema_collegamenti.svg schema/schema_collegamenti.png
python3 schema/genera_schedina_originale.py && convert schema/schema_schedina_originale.svg schema/schema_schedina_originale.png
```

- `pio` non è nel PATH: usa `~/.platformio/penv/bin/pio`. Compilatore e framework stanno in `~/.platformio`, comuni a tutti i progetti; `firmware/.pio/` è rigenerabile ed esclusa da git.
- Il simulatore richiede `libsdl2-dev` (non installato al 27 dicembre 2026) e LovyanGFX, che scarica `pio`. Senza installarlo: estrai i pacchetti in una cartella temporanea e imposta `SDL_FLAGS` e `SDL_LIB`.
- Dopo una modifica al firmware: prove della logica e compilazione di `cyd`, `cyd_st7789` e `cyd_ili9341`. Se tocchi `ui.*`, anche il simulatore, e guarda le immagini.

## Hardware

Scheda ESP32-2432S028 ("Cheap Yellow Display"), doppia USB, touch resistivo, 320×240.

| Funzione | Piedino |
|---|---|
| Pedalata (reed verso GND) | IO27, CN1 |
| Battito (OUT della schedina o OUTPUT dell'AD8232) | IO35, P3; solo ingresso, senza pull-up interno |
| Libero | IO22, CN1 |
| Retroilluminazione: non usare | IO21 |
| Alimentazione 5 V | VIN e GND di P1 |

- **Schedina battito** `QW-002B` / `TX2132`, 3 V. Lato giallo, fili verdi a sinistra, dall'alto: 1 = −, 2 = OUT, 3 = vuota, 4 = +. Ricavato da scritte e piste in foto, da confermare col tester. Il filo rosso della scheda vecchia **non** è il + delle pile.
- **Manopole:** due cavi da 2 fili, uno per mano, già collegati alla schedina.
- **Case originale:** circa 170×140×22 mm, finestra 74×44 mm (misure dell'utente). Le altre quote vengono da foto, con errore fino al 10%.
- **Montaggio:** scheda capovolta (`ruota`, attivo di partenza); USB non raggiungibile a scheda montata; power bank fuori dal case.

## Sicurezza: da mantenere in schemi e istruzioni

- Manopole solo con alimentazione a batteria: mai con la scheda collegata a PC o caricatore da rete.
- Mai USB e P1 insieme; polarità di P1 da controllare col tester.
- IO27 e IO35 accettano al massimo 3,3 V.
- I 4 bulloni metallici del fondo vanno isolati.

## Scelte da non rompere

- `cadenza.h`, `battito.h`, `impulsi.h`, `allenamento.h` e `archivio.h` non dipendono da Arduino: così si provano al PC.
- `micros()` riparte da zero ogni 71 minuti: usa solo differenze `uint32_t`.
- Il piedino del battito lo configura solo `taskBattito`, che cambia modo tra ADC e interrupt; `battito` e `impulsiB` si leggono con `mtxB`.
- Una misura di battito incerta vale 0: meglio nessun numero che uno sbagliato.
- `aImpulsi` (attivo di partenza) sceglie la schedina originale; l'AD8232 deve restare selezionabile.
- Una nuova impostazione va aggiunta in `archivio.h` in tre punti (struttura, lettura, scrittura) e nella prova dell'archivio.

## Modello 3D

Progetto modificabile online, privato: https://claude.ai/artifact/UXfReQiBTpoMT4FH6q9ztF
