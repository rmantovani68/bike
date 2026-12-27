# Computer da spinning con ESP32-2432S028

| Cartella | Contenuto |
|---|---|
| `firmware/` | programma per la scheda (PlatformIO) e prove da PC |
| `schema/` | `schema_collegamenti`: con il modulo AD8232. `schema_schedina_originale`: variante che riusa la schedina battito del vecchio computer |
| `mascherina/` | parti da stampare per montare la scheda nel case originale |
| `case/` | primo case completo: **non serve più** |
| `schermate/` | immagini dell'interfaccia, generate dal codice vero |

## Cosa comprare oltre alla scheda

| Pezzo | Note |
|---|---|
| Modulo **AD8232** (ECG) | **aspetta a comprarlo** finché non hai provato la schedina battito originale. Senza quella è indispensabile: le manopole danno un segnale di circa 1 mV, che l'ESP32 da solo non legge |
| 3 cavetti 4 poli passo **1,25 mm** (PicoBlade / "JST 1.25") | per CN1, P3 e P1; uno è di solito già nella confezione |
| Power bank USB, che resta fuori dal case, e un cavo USB-A da tagliare | porta i 5 V al connettore P1 |
| Resistenza 10 kΩ, condensatore 100 nF | antidisturbo per il sensore di pedalata |
| 3 connettori uguali a quelli del computer attuale | per non tagliare i cavi della bici |

Perché il power bank e non le 18650: ha già carica e protezione, non richiede saldature sulle celle e tiene isolate dalla rete le piastre che tocchi con le mani.
**Attenzione allo spegnimento automatico:** molti power bank si spengono da soli quando il consumo è basso, soprattutto con la scheda in sospensione.
In quel caso pedalare non la risveglia: premi il tasto del power bank. Se si spegne anche mentre pedali, serve un modello con modalità per bassi consumi ("low current" o "trickle").

**Non usare le manopole mentre la scheda è collegata a un PC o a un caricatore da parete.**

## 1. Riconoscere i cavi della bici

Con il tester su Ω, a computer vecchio scollegato:

- **Sensore di pedalata:** due fili; girando i pedali passa da "aperto" a circa 0 Ω a ogni passaggio del magnete.
- **Manopole:** due cavi da 2 fili, uno per mano. Ogni filo deve avere continuità con una sola piastra della sua manopola.
  - Collega un filo della destra a RA, uno della sinistra a LA, e gli altri due insieme a RL.
  - Se i due fili di un cavo hanno continuità tra loro (0 Ω circa), fermati: quella manopola ha una sola piastra o un corto, e lo schema va adattato.
- **Schedina battito originale** (`QW-002B`): lato giallo verso di te, fili verdi a sinistra; dall'alto: 1 = −, 2 = OUT, 3 = vuota, 4 = +.
  Sulla scheda vecchia − e + sono collegati direttamente ai punti delle pile. Il filo rosso NON è il + delle pile.
- Se le manopole hanno un circuito diverso da questo (3 fili con alimentazione), fermati: lo schema va adattato.

## 2. Caricare il firmware

Serve [PlatformIO](https://platformio.org/). Dalla cartella `firmware`, con la scheda collegata al PC e le manopole **scollegate**:

```bash
pio run -e cyd -t upload
```

Se lo schermo resta bianco o nero prova `-e cyd_st7789`, poi `-e cyd_ili9341`. Se i colori sono in negativo: Impostazioni → *Colori +/-*.
Se il tocco è spostato tieni premuto lo **schermo per 10 secondi** in un punto qualsiasi (o BOOT per 2 secondi, a case aperto): parte la calibrazione.

## 3. Montaggio nel case originale

1. Carica il firmware **prima** di montare: a scheda montata la presa USB non è raggiungibile.
2. Taglia il cavo USB-A. Col tester trova i fili 5 V (di solito rosso) e GND (di solito nero); isola gli altri. Portali a VIN e GND di P1.
   Controlla la polarità due volte e non collegare mai USB e P1 insieme.
3. Stampa la `dima` e appoggiala dentro il frontale: ogni foro delle colonnine deve vedersi per intero nella sua asola.
4. Solo se combacia stampa `mascherina`, `staffa_alta`, `staffa_bassa` e 4 `distanziale`.
5. Copri con nastro isolante i 4 bulloni del fondo.
6. Accendi, centra l'immagine in altezza nella finestra e stringi le viti.

La scheda va montata capovolta, con P3, CN1 e microSD in alto. Il firmware ne tiene già conto; se l'immagine è al contrario: Impostazioni → *Capovolgi*.

## 4. Prima accensione

1. Impostazioni (in alto a destra) → **Prova sensori**: girando i pedali gli impulsi salgono; con le mani ferme sulle manopole compaiono picchi regolari.
   Il tasto in basso sceglie il sensore del battito: **schedina originale** (di partenza, legge gli impulsi) oppure **AD8232** (legge l'onda).
   Con la schedina vedi anche quanti battiti sono arrivati e quanto dura l'impulso.
   - *Nessun impulso* dopo 20 secondi: controlla +, − e OUT; poi passa a "AD8232" senza cambiare i fili e guarda se la traccia si muove.
   - *Disturbo*: filo OUT o GND scollegato, oppure troppi fronti per battito.
2. **Taratura pedalata**: 10 giri esatti, poi Salva. Serve perché il magnete può stare sul volano (più impulsi per giro).
3. **Metri per giro**: 6,0 di partenza; cambialo per far coincidere velocità e distanza con il computer attuale.
4. Facoltativo: **Wi-Fi per data/ora**. La scheda non ha un orologio; senza Wi-Fi gli allenamenti restano "senza data". La password è salvata in chiaro nella scheda.

## Funzioni

- Fino a 6 utenti, ognuno con età, peso, FC massima, intervalli personali e storico (ultimi 200 allenamenti).
- Pedalata libera; obiettivo di tempo, distanza, calorie o zona cardiaca; 6 programmi più uno personalizzabile.
- Cadenza, battito con zona colorata, velocità, distanza, calorie, avviso di FC alta (oltre il 95% della massima).
- Pausa automatica da fermo; schermo attenuato dopo 2 minuti; sospensione dopo 10 minuti, risveglio pedalando.
- Prima della sospensione salva da solo l'allenamento in corso o finito, se dura almeno un minuto e non lo hai scartato.
- Esportazione in CSV su microSD (FAT32), un file per utente.

## Limiti

- Le **calorie sono una stima**: con il battito usa la formula di Keytel (2005), senza battito solo la cadenza, perché la resistenza del freno non è misurata.
- **Velocità e distanza sono convenzionali**, come su ogni spin bike.
- Il battito dalle manopole richiede mani ferme e un po' umide. Non è uno strumento medico.
- La scheda non ha altoparlante: i suoni si sentono solo collegandone uno da 8 Ω al connettore P4.

## Prove da PC

```bash
g++ -std=c++17 -O2 -Isrc test_pc/test_logica.cpp -o /tmp/prove && /tmp/prove
```

`test_pc/simula_schermi.cpp` usa l'interfaccia vera, la percorre con tocchi simulati e salva le schermate (richiede SDL2 e LovyanGFX).
