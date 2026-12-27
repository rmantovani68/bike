#pragma once
// Cadenza dagli istanti degli impulsi del sensore di pedalata. Nessuna dipendenza da Arduino.
#include <stdint.h>

class Cadenza {
 public:
  static constexpr int N = 32;
  void impostaImpulsiPerPedalata(float p) { ppr_ = p < 0.1f ? 0.1f : p; }
  void impulso(uint32_t us) {
    t_[testa_] = us; testa_ = (testa_ + 1) % N; if (n_ < N) n_++;
    totale_++;
  }
  uint32_t totale() const { return totale_; }

  float rpm(uint32_t oraUs) {
    if (n_ < 2) return 0;
    const uint32_t ultimo = el(0), fermo = oraUs - ultimo;
    // sotto ~12 pedalate/min consideriamo i pedali fermi
    const float fermoMaxUs = 60e6f / (12.0f * ppr_);
    const uint32_t soglia = fermoMaxUs > 5e6f ? 5000000u : (fermoMaxUs < 1.5e6f ? 1500000u : (uint32_t)fermoMaxUs);
    if (fermo > soglia) { n_ = 0; return 0; }
    // media sugli impulsi degli ultimi ~2,5 s (almeno un intervallo)
    int k = 1;
    while (k + 1 < n_ && (ultimo - el(k)) < 2500000u && (ultimo - el(k + 1)) < 3500000u) k++;
    const float dt = (float)(ultimo - el(k));
    if (dt <= 0) return 0;
    float r = 60e6f * k / (dt * ppr_);
    // se il prossimo impulso tarda, la cadenza sta calando: non puo' superare questo valore
    if (fermo > 0) { float tetto = 60e6f / ((float)fermo * ppr_); if (tetto < r) r = tetto; }
    return r > 250 ? 0 : r;
  }

 private:
  uint32_t el(int i) const { return t_[(testa_ - 1 - i + 2 * N) % N]; }
  uint32_t t_[N] = {}; int testa_ = 0, n_ = 0; uint32_t totale_ = 0; float ppr_ = 1;
};
