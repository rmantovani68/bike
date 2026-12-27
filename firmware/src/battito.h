#pragma once
// Frequenza cardiaca dal segnale ECG delle manopole (AD8232), campionato a 250 Hz.
// Catena ispirata a Pan-Tompkins: media mobile -> derivata -> quadrato -> integrazione -> soglia adattiva.
#include <stdint.h>
#include <string.h>

// Media degli intervalli (max 8) vicini alla mediana; 0 se troppo irregolari o fuori da 40-215 bpm.
inline int bpmDaIntervalli(const float* rr, int n, float unitaAlMinuto) {
  if (n < 1 || n > 8) return 0;
  float v[8]; for (int i = 0; i < n; i++) { float x = rr[i]; int j = i; while (j > 0 && v[j - 1] > x) { v[j] = v[j - 1]; j--; } v[j] = x; }
  const float med = (n & 1) ? v[n / 2] : (v[n / 2] + v[n / 2 - 1]) / 2;
  int buoni = 0; float somma = 0;
  for (int i = 0; i < n; i++) if (v[i] > med * 0.88f && v[i] < med * 1.12f) { buoni++; somma += v[i]; }
  if (buoni * 100 < n * 75) return 0;          // battiti troppo irregolari = disturbo
  const int b = (int)(unitaAlMinuto * buoni / somma + 0.5f);
  return (b < 40 || b > 215) ? 0 : b;
}

class Battito {
 public:
  static constexpr int FS = 250;

  void campione(int mv) {   // 0..3300 mV
    n_++;
    // 1) contatto: segnale incollato ai limiti = mani non sulle manopole
    if (mv < 120 || mv > 3000) { if (sat_ < 500) sat_ += 2; } else if (sat_ > 0) sat_--;
    if (sat_ > 125) { azzera(); contatto_ = false; traccia(0); return; }
    if (sat_ < 20) contatto_ = true;

    // 2) media mobile di 5 campioni (20 ms): annulla i 50 Hz e i 100 Hz della rete
    s5_ += mv - m5_[i5_]; m5_[i5_] = mv; i5_ = (i5_ + 1) % 5;
    const float x = s5_ / 5.0f;
    base_ += (x - base_) * 0.02f;              // linea di base lenta
    traccia(x - base_);

    // 3) derivata su 16 ms, quadrato, integrazione su 100 ms
    const float d = x - x4_[ix_]; x4_[ix_] = x; ix_ = (ix_ + 1) % 4;
    const float q = d * d;
    sI_ += q - mI_[iI_]; mI_[iI_] = q; iI_ = (iI_ + 1) % LI;
    if (iI_ == 0) { sI_ = 0; for (float v : mI_) sI_ += v; }   // evita deriva numerica
    const float e = sI_ / LI;
    if (n_ < FS / 2) return;                   // assestamento

    // 4) massimi locali dell'energia; l'istante e' il baricentro dell'impulso, piu' stabile del massimo (cima piatta)
    if (attesa_) { if (e >= ultimaE_) { attesa_ = false; picco_ = 0; pe_ = pt_ = 0; t0_ = n_; } }
    else {
      const float w = e * e; pe_ += w; pt_ += w * (n_ - t0_);
      if (e > picco_) { picco_ = e; tPicco_ = n_; }
      else if (picco_ > 0 && e < picco_ * 0.5f && n_ - tPicco_ > 5) { valuta(picco_, t0_ + pt_ / pe_); attesa_ = true; }
    }
    ultimaE_ = e;
    // se per 2 s non si trova nulla la soglia e' troppo alta: si dimezza
    if (n_ - tQRS_ > 2 * FS && n_ - tAdatta_ > FS) { seg_ *= 0.5f; tAdatta_ = n_; }
  }

  // 0 se la misura non e' affidabile
  int bpm() const {
    if (!contatto_ || nrr_ < 6 || n_ - tQRS_ > 3 * FS || seg_ < 5 * rum_) return 0;   // picchi poco distinti = rumore
    return bpmDaIntervalli(rr_, nrr_, 60.0f * FS);
  }
  bool contatto() const { return contatto_; }

  // ultimi secondi di traccia per la schermata di prova (62,5 punti/s)
  static constexpr int LT = 256;
  void copiaTraccia(int16_t* out) const { for (int i = 0; i < LT; i++) out[i] = tr_[(it_ + i) % LT]; }

 private:
  static constexpr int LI = 25;
  void valuta(float p, float tf) {
    const uint32_t t = (uint32_t)tf; const float dt = tf - tBattito_;
    if (seg_ == 0) { seg_ = p; tQRS_ = t; tBattito_ = tf; return; }
    const float soglia = rum_ + 0.3f * (seg_ - rum_);
    if (p > soglia && p > 4.0f && dt > 0.27f * FS) {
      const float lim = seg_ * 4; seg_ += 0.2f * ((p < lim ? p : lim) - seg_);
      if (dt < 1.6f * FS) { memmove(rr_ + 1, rr_, sizeof(float) * 7); rr_[0] = dt; if (nrr_ < 8) nrr_++; }
      else nrr_ = 0;
      tQRS_ = t; tBattito_ = tf;
    } else if (dt > 0.27f * FS) rum_ += 0.1f * (p - rum_);
  }
  void traccia(float v) { if (n_ % 4 == 0) { tr_[it_] = (int16_t)(v > 2000 ? 2000 : v < -2000 ? -2000 : v); it_ = (it_ + 1) % LT; } }
  void azzera() { nrr_ = 0; seg_ = rum_ = picco_ = 0; tQRS_ = n_; tBattito_ = n_; attesa_ = true; }

  uint32_t n_ = 0, tQRS_ = 0, tPicco_ = 0, tAdatta_ = 0;
  int m5_[5] = {}, i5_ = 0; int s5_ = 0; float x4_[4] = {}; int ix_ = 0;
  float mI_[LI] = {}, sI_ = 0; int iI_ = 0;
  float base_ = 1650, picco_ = 0, seg_ = 0, rum_ = 0, ultimaE_ = 0; bool attesa_ = true;
  float pe_ = 0, pt_ = 0, tBattito_ = 0; uint32_t t0_ = 0;
  float rr_[8] = {}; int nrr_ = 0; int sat_ = 0; bool contatto_ = false;
  int16_t tr_[LT] = {}; int it_ = 0;
};
