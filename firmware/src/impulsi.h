#pragma once
// Frequenza cardiaca da una schedina che da' un impulso per battito (quella del computer originale).
// Riceve ogni cambio di livello con il suo istante in us: vede anche impulsi da 1 ms o meno, positivi o negativi.
#include <stdint.h>
#include <string.h>
#include "battito.h"

class BattitoImpulsi {
 public:
  void azzera() { *this = BattitoImpulsi(); }

  // livello = stato del piedino dopo il cambio
  void fronte(uint32_t t, bool livello) {
    if (visto_ && livello == liv_) { cambio(t, !livello); }   // i due fronti sono arrivati insieme: impulso brevissimo
    cambio(t, livello);
  }
  // da chiamare spesso, dopo aver consegnato tutti i fronti
  void aggiorna(uint32_t ora) {
    ora_ = ora;
    if (haBattito_ && ora - tBattito_ > 3000000u) { haBattito_ = false; nrr_ = 0; disturbo_ = false; }
    while (nf_ && ora - fasi_[(if_ + LF - nf_) % LF].fine > 5000000u) nf_--;
  }

  int bpm() const { return !haBattito_ || disturbo_ || nrr_ < 5 ? 0 : bpmDaIntervalli(rr_, nrr_, 60e6f); }
  bool contatto() const { return haBattito_ && !disturbo_; }
  bool disturbo() const { return disturbo_; }                 // troppi fronti per battito: filo scollegato o rete a 50 Hz
  uint32_t battiti() const { return battiti_; }
  bool positivo() const { return alto_ <= basso_; }           // l'impulso e' lo stato piu' breve
  uint32_t durataUs() const { return positivo() ? ultAlto_ : ultBasso_; }

  // ultimi 4 s circa, 16 ms per punto; un impulso breve occupa comunque un punto
  void copiaTraccia(int16_t* out) const {
    constexpr int LT = Battito::LT; memset(out, 0, sizeof(int16_t) * LT);
    for (int i = 0; i < nf_; i++) {
      const Fase1& f = fasi_[(if_ + LF - 1 - i) % LF]; if (f.liv != positivo()) continue;
      const int64_t b = LT - 1 - (int64_t)((ora_ - f.fine) / 16000), a = b - f.dur / 16000;
      for (int64_t k = a < 0 ? 0 : a; k <= b; k++) out[k] = 1000;
    }
  }

 private:
  struct Fase1 { uint32_t fine, dur; bool liv; };
  static constexpr int LF = 48;
  static constexpr uint32_t REFRATTARIO = 270000;             // 222 bpm
  static constexpr int MAX_EXTRA = 4;

  void cambio(uint32_t t, bool livello) {
    if (visto_) {                                             // si chiude la fase precedente
      uint32_t d = t - tFronte_; if (d > 5000000u) d = 5000000u;
      float& m = liv_ ? alto_ : basso_; m = m == 0 ? d : m + 0.2f * (d - m);
      (liv_ ? ultAlto_ : ultBasso_) = d;
      fasi_[if_] = {t, d, liv_}; if_ = (if_ + 1) % LF; if (nf_ < LF) nf_++;
    }
    visto_ = true; liv_ = livello; tFronte_ = t;
    if (livello) salita(t);                                   // un solo verso: un impulso largo non conta due volte
  }
  void salita(uint32_t t) {
    const uint32_t dt = t - tBattito_;
    if (haBattito_ && dt < REFRATTARIO) { if (++extra_ > MAX_EXTRA) { disturbo_ = true; nrr_ = 0; } return; }
    if (haBattito_ && extra_ <= MAX_EXTRA) {
      disturbo_ = false;
      if (dt < 1600000u) { memmove(rr_ + 1, rr_, sizeof(float) * 7); rr_[0] = dt; if (nrr_ < 8) nrr_++; } else nrr_ = 0;
    }
    if (!disturbo_) battiti_++;
    haBattito_ = true; tBattito_ = t; extra_ = 0;
  }

  bool visto_ = false, liv_ = false, haBattito_ = false, disturbo_ = false;
  uint32_t tFronte_ = 0, tBattito_ = 0, ora_ = 0, battiti_ = 0, ultAlto_ = 0, ultBasso_ = 0; int extra_ = 0;
  float alto_ = 0, basso_ = 0, rr_[8] = {}; int nrr_ = 0;
  Fase1 fasi_[LF] = {}; int if_ = 0, nf_ = 0;
};
