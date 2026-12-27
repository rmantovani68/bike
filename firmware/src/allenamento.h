#pragma once
// Profili, programmi e motore della sessione. Nessuna dipendenza da Arduino.
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <vector>

struct Profilo {
  int id = 0; char nome[13] = "";
  int eta = 40, peso = 75; bool donna = false;
  int fcMax = 0;                       // 0 = calcolata dall'eta'
  // allenamento a intervalli personalizzato
  int riscMin = 5, ripetizioni = 8, lavoroSec = 30, recuperoSec = 60, defMin = 5, rpmLavoro = 100, rpmRecupero = 75;
  int fcMassima() const { return fcMax > 0 ? fcMax : (int)lroundf(208 - 0.7f * eta); }
  int zona(int bpm) const {            // 0 = sotto zona 1, poi 1..5 (50-60-70-80-90% di FCmax)
    const float p = 100.0f * bpm / fcMassima();
    return p < 50 ? 0 : p < 60 ? 1 : p < 70 ? 2 : p < 80 ? 3 : p < 90 ? 4 : 5;
  }
};

struct Fase { const char* nome; uint16_t sec; uint8_t rpmMin, rpmMax, sforzo; };   // sforzo 1..10
constexpr int N_PROGRAMMI = 7;
inline const char* nomeProgramma(int i) {
  static const char* n[] = {"Principiante", "Brucia grassi", "Intervalli HIIT", "Salita", "Piramide", "Resistenza", "Personalizzato"};
  return n[i];
}
inline const char* descrProgramma(int i) {
  static const char* n[] = {"ritmo facile, cambi dolci", "passo costante in zona 2", "8 scatti da 30 secondi", "resistenza che cresce",
                            "blocchi da 1 a 4 minuti", "tre blocchi lunghi", "i tuoi intervalli"};
  return n[i];
}
inline std::vector<Fase> creaProgramma(int i, const Profilo& p) {
  std::vector<Fase> f;
  auto a = [&](const char* n, int s, int lo, int hi, int e) { f.push_back({n, (uint16_t)s, (uint8_t)lo, (uint8_t)hi, (uint8_t)e}); };
  switch (i) {
    case 0: a("Riscaldamento", 300, 60, 75, 2); for (int k = 0; k < 3; k++) { a("Ritmo", 180, 75, 85, 4); a("Recupero", 60, 60, 75, 2); } a("Defaticamento", 180, 55, 70, 1); break;
    case 1: a("Riscaldamento", 300, 65, 80, 2); a("Passo costante", 1260, 75, 90, 4); a("Defaticamento", 240, 60, 75, 2); break;
    case 2: a("Riscaldamento", 300, 70, 85, 3); for (int k = 0; k < 8; k++) { a("SCATTO", 30, 95, 115, 9); a("Recupero", 60, 65, 80, 2); } a("Defaticamento", 180, 60, 75, 1); break;
    case 3: a("Riscaldamento", 300, 75, 85, 3); for (int k = 0; k < 5; k++) { a("Salita", 180, 60, 72, 5 + k); a("Pianura", 60, 80, 90, 3); } a("Defaticamento", 300, 60, 75, 1); break;
    case 4: a("Riscaldamento", 300, 70, 85, 3); for (int m : {1, 2, 3, 4, 3, 2, 1}) { a("Spinta", m * 60, 85, 100, 7); if (m != 1 || f.size() < 4) a("Recupero", 60, 65, 80, 2); } a("Defaticamento", 240, 60, 75, 1); break;
    case 5: a("Riscaldamento", 360, 70, 85, 3); for (int k = 0; k < 3; k++) { a("Blocco", 600, 80, 92, 6); a("Recupero", 120, 65, 80, 2); } a("Defaticamento", 180, 60, 75, 1); break;
    default:
      if (p.riscMin) a("Riscaldamento", p.riscMin * 60, 60, 85, 3);
      for (int k = 0; k < p.ripetizioni; k++) { a("Lavoro", p.lavoroSec, p.rpmLavoro - 5, p.rpmLavoro + 5, 8); if (p.recuperoSec) a("Recupero", p.recuperoSec, p.rpmRecupero - 7, p.rpmRecupero + 7, 2); }
      if (p.defMin) a("Defaticamento", p.defMin * 60, 55, 75, 1);
  }
  return f;
}
inline int durata(const std::vector<Fase>& f) { int s = 0; for (auto& x : f) s += x.sec; return s; }

enum Modo { LIBERO, TEMPO, DISTANZA, CALORIE, ZONA, PROGRAMMA };

struct Riepilogo {
  int64_t quando = 0; char tipo[20] = "";
  int sec = 0, metri = 0, kcal = 0, rpmMed = 0, rpmMax = 0, fcMed = 0, fcMax = 0; int zone[5] = {};
};

class Sessione {
 public:
  void avvia(const Profilo& p, Modo m, int obiettivo, int prog, float metriPedalata) {
    *this = Sessione(); prof = p; modo = m; ob = obiettivo; svil = metriPedalata;
    if (m == PROGRAMMA) { fasi = creaProgramma(prog, p); strncpy(tipo, nomeProgramma(prog), sizeof tipo - 1); }
    else { static const char* n[] = {"Libera", "A tempo", "A distanza", "A calorie", "Zona cardio"}; strncpy(tipo, n[m], sizeof tipo - 1); }
  }
  // dt in secondi, pedalate = giri fatti da ultima chiamata, fc 0 se assente
  // ritorna true quando inizia una nuova fase o si raggiunge l'obiettivo
  bool passo(float dt, float rpm, float pedalate, int fc) {
    if (pausa || finita) return false;
    fermoDa = rpm > 0 ? 0 : fermoDa + dt;
    metri += pedalate * svil;
    if (fermoDa > 3 || (sec == 0 && rpm <= 0)) return false;      // pausa automatica
    sec += dt;
    kcal += kcalMin(rpm, fc) * dt / 60;
    if (rpm > 0) { sRpm += rpm * dt; tRpm += dt; if (rpm > rpmMax) rpmMax = rpm; }
    if (fc > 0) { sFc += fc * dt; tFc += dt; if (fc > fcMax) fcMax = fc; int z = prof.zona(fc); if (z) zone[z - 1] += dt; }
    if (modo == PROGRAMMA) {
      tFase += dt;
      if (tFase >= fasi[fase].sec) {
        tFase -= fasi[fase].sec;
        if (fase + 1 < (int)fasi.size()) fase++; else { finita = true; tFase = fasi[fase].sec; }
        return true;
      }
    } else if (!raggiunto && avanzamento() >= 1) { raggiunto = true; return true; }
    return false;
  }
  bool autoPausa() const { return !pausa && (fermoDa > 3 || sec == 0); }
  float avanzamento() const {
    switch (modo) {
      case TEMPO: return sec / (ob * 60.0f);
      case DISTANZA: return metri / (ob * 1000.0f);
      case CALORIE: return kcal / ob;
      case PROGRAMMA: return sec / durata(fasi);
      default: return 0;
    }
  }
  float kcalMin(float rpm, int fc) const {
    // Con battito valido: Keytel et al. 2005. Altrimenti stima dalla sola cadenza (la resistenza non e' misurata).
    if (fc >= 90) {
      float k = prof.donna ? (-20.4022f + 0.4472f * fc - 0.1263f * prof.peso + 0.074f * prof.eta)
                           : (-55.0969f + 0.6309f * fc + 0.1988f * prof.peso + 0.2017f * prof.eta);
      k /= 4.184f; if (k > 0) return k;
    }
    if (rpm <= 0) return 0;
    float met = 3.5f + (rpm - 50) * 0.09f; if (met < 2.5f) met = 2.5f; if (met > 10) met = 10;
    return met * 3.5f * prof.peso / 200;
  }
  Riepilogo riepilogo(int64_t quando) const {
    Riepilogo r; r.quando = quando; memcpy(r.tipo, tipo, sizeof r.tipo);
    r.sec = sec; r.metri = metri; r.kcal = kcal + 0.5f; r.rpmMax = rpmMax + 0.5f; r.fcMax = fcMax;
    r.rpmMed = tRpm > 0 ? sRpm / tRpm + 0.5f : 0; r.fcMed = tFc > 0 ? sFc / tFc + 0.5f : 0;
    for (int i = 0; i < 5; i++) r.zone[i] = zone[i];
    return r;
  }
  Profilo prof; Modo modo = LIBERO; int ob = 0; char tipo[20] = ""; float svil = 6;
  std::vector<Fase> fasi; int fase = 0; float tFase = 0;
  float sec = 0, metri = 0, kcal = 0, rpmMax = 0, fcMax = 0, zone[5] = {}, fermoDa = 0;
  bool pausa = false, finita = false, raggiunto = false;
 private:
  float sRpm = 0, tRpm = 0, sFc = 0, tFc = 0;
};
