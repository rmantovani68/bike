// Prove sul PC:  g++ -std=c++17 -O2 -Isrc test_pc/test_logica.cpp -o /tmp/t && /tmp/t
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <time.h>
#include "archivio.h"
#include "battito.h"
#include "cadenza.h"
#include "impulsi.h"
static int falliti = 0, fatti = 0;
#define OK(c, ...) do { fatti++; if (!(c)) { falliti++; printf("FALLITO r%d: %s  ", __LINE__, #c); printf(__VA_ARGS__); puts(""); } } while (0)

static std::mt19937 rng(7);
static double rnd() { return std::normal_distribution<double>(0, 1)(rng); }
struct Ecg { double t = 0, fase = 0; double bpm, rete, rumore, deriva, muscolo, ampR, var;
  int prossimo() { t += 1 / 250.0; static double jit = 0; fase += bpm / 60 / 250 * (1 + jit); if (fase >= 1) { fase -= 1; jit = var * rnd(); }
    auto on = [&](double c, double s, double a) { double d = (fase - c) * 60 / bpm; return a * exp(-d * d / (2 * s * s)); };
    double v = on(.3, .012, ampR) - on(.27, .010, ampR * .15) - on(.335, .012, ampR * .25) + on(.15, .025, ampR * .12) + on(.3 + .28 * sqrt(bpm / 60) , .045, ampR * .28);
    v += rete * sin(2 * M_PI * 50 * t) + deriva * sin(2 * M_PI * .3 * t) + rumore * rnd(); if (fmod(t, 7) < .4) v += muscolo * rnd();
    v += 1650; return v < 0 ? 0 : v > 3300 ? 3300 : (int)v; } };

int main() {
  // --- cadenza ---
  for (float ppr : {1.f, 4.f}) for (float r : {30.f, 60.f, 90.f, 120.f}) {
    Cadenza c; c.impostaImpulsiPerPedalata(ppr); uint32_t t = 4294000000u; double p = 60e6 / (r * ppr);   // attraversa anche il giro di micros()
    for (int i = 0; i < 40; i++) c.impulso(t + (uint32_t)(i * p));
    const uint32_t u = t + (uint32_t)(39 * p); float v = c.rpm(u + 1000); OK(fabs(v - r) < 1, "atteso %.0f letto %.1f", r, v);
    OK(c.rpm(u + (uint32_t)(p * 1.5) ) < r * .7, "deve calare"); OK(c.rpm(u + 6000000) == 0, "deve fermarsi");
  }
  // --- battito: condizioni via via peggiori ---
  struct { const char* n; double rete, rumore, deriva, musc, amp, var; double minPerc; } cs[] = {
    {"pulito", 0, 5, 20, 0, 700, .02, 95}, {"rete 50 Hz", 300, 10, 80, 0, 600, .03, 90}, {"debole", 80, 15, 60, 0, 250, .03, 90}, {"mani in moto", 100, 25, 150, 150, 600, .04, 60}};
  for (auto& k : cs) for (int bpm : {55, 75, 100, 130, 160, 185}) {
    Battito b; Ecg e{0, 0, (double)bpm, k.rete, k.rumore, k.deriva, k.musc, k.amp, k.var}; int val = 0, giusti = 0, sbagl = 0, tot = 0;
    for (int i = 0; i < 250 * 60; i++) { b.campione(e.prossimo()); if (i > 250 * 12 && i % 250 == 0) { tot++; int v = b.bpm(); if (v) { val++; if (abs(v - bpm) <= std::max(5.0, bpm * .04)) giusti++; else sbagl++; } } }
    printf("  %-13s %3d bpm: letture %3d%%, sbagliate %d%%\n", k.n, bpm, val * 100 / tot, sbagl * 100 / tot);
    OK(giusti * 100 / tot >= k.minPerc, "%s %d", k.n, bpm); OK(sbagl * 100 / tot <= 3, "%s %d errate %d/%d", k.n, bpm, sbagl, tot);
  }
  { Battito b; int v = 0; for (int i = 0; i < 250 * 60; i++) { b.campione(3300); v += b.bpm() > 0; } OK(!v && !b.contatto(), "manopole libere"); }
  { Battito b; int v = 0; for (int i = 0; i < 250 * 60; i++) { b.campione(1650 + 60 * rnd()); if (i % 250 == 0) v += b.bpm() > 0; } printf("  solo rumore: %d letture false su 60\n", v); OK(v <= 3, "rumore %d", v); }
  { Battito b; Ecg e{0, 0, 80, 50, 10, 30, 0, 600, .02}; for (int i = 0; i < 5000; i++) b.campione(e.prossimo()); OK(b.bpm() > 0, "a"); for (int i = 0; i < 1000; i++) b.campione(3300); OK(b.bpm() == 0, "staccato"); for (int i = 0; i < 2500; i++) b.campione(e.prossimo()); OK(abs(b.bpm() - 80) < 5, "ripresa %d", b.bpm()); }
  // --- battito a impulsi: larghezze e versi diversi, attraversando il giro di micros() ---
  for (uint32_t lar : {100u, 1000u, 6000u, 150000u}) for (bool pos : {true, false}) for (int bpm : {45, 75, 130, 185, 205}) {
    BattitoImpulsi b; double t = 4290000000.0; int buone = 0, sbagl = 0, tot = 0; int16_t tr[Battito::LT];
    for (int i = 0; i < 60; i++) { t += 60e6 / bpm * (1 + .03 * rnd()); const uint32_t a = (uint32_t)(uint64_t)t;
      b.fronte(a, pos); b.fronte(a + lar, !pos); b.aggiorna(a + lar + 1000); if (i > 8) { tot++; int v = b.bpm(); if (v) { if (abs(v - bpm) <= std::max(4.0, bpm * .04)) buone++; else sbagl++; } } }
    OK(buone * 100 / tot >= 95 && sbagl * 100 / tot <= 3, "%u us %d bpm: %d/%d, errate %d", lar, bpm, buone, tot, sbagl);
    OK(b.contatto(), "contatto"); if (lar < 25e6 / bpm) OK(b.positivo() == pos && b.durataUs() == lar, "verso o durata %u", b.durataUs());   // oltre meta' battito il verso non e' definibile
    b.copiaTraccia(tr); int pic = 0; for (int i = 1; i < Battito::LT; i++) pic += tr[i] && !tr[i - 1]; OK(pic >= 2, "traccia %d", pic);
    b.aggiorna((uint32_t)(uint64_t)t + 4000000u); OK(!b.bpm() && !b.contatto(), "mani tolte");
  }
  { BattitoImpulsi b; uint32_t t = 0; for (int i = 0; i < 40; i++) { t += 800000; b.fronte(t, true); b.fronte(t + 300, false); b.fronte(t + 700, true); b.fronte(t + 1500, false); b.aggiorna(t + 2000); } OK(abs(b.bpm() - 75) <= 1, "rimbalzi %d", b.bpm()); }
  { BattitoImpulsi b; uint32_t t = 0; for (int i = 0; i < 40; i++) { t += 800000; b.fronte(t, false); b.aggiorna(t + 9); } OK(abs(b.bpm() - 75) <= 1, "fronti persi %d", b.bpm()); }
  for (int per : {10000, 2000}) { BattitoImpulsi b; uint32_t t = 0; int v = 0; for (int i = 0; i < 60000; i++) { t += per; b.fronte(t, i & 1); b.aggiorna(t); v += b.bpm() > 0; } OK(!v && b.disturbo() && !b.contatto(), "50 Hz: %d", v); }
  { BattitoImpulsi b; double t = 0; int v = 0, n = 0; std::exponential_distribution<double> e(1.5); for (int i = 0; i < 2000; i++) { t += e(rng) * 1e6; uint32_t a = (uint32_t)(uint64_t)t; b.fronte(a, true); b.fronte(a + 1000, false); b.aggiorna(a + 1001); n++; v += b.bpm() > 0; } printf("  impulsi casuali: %d letture false su %d\n", v, n); OK(v * 100 <= n * 5, "casuali"); }
  // --- programmi e sessione ---
  Profilo p; p.id = 1; strcpy(p.nome, "PROVA"); OK(p.fcMassima() == 180, "%d", p.fcMassima()); OK(p.zona(130) == 3 && p.zona(170) == 5 && p.zona(80) == 0, "zone");
  for (int i = 0; i < N_PROGRAMMI; i++) {
    auto f = creaProgramma(i, p); int d = durata(f); printf("  %-15s %2d fasi %d:%02d\n", nomeProgramma(i), (int)f.size(), d / 60, d % 60);
    OK(d >= 600 && d <= 3600, "durata"); for (auto& x : f) OK(x.sec > 0 && x.rpmMin < x.rpmMax && x.sforzo <= 10, "fase");
    Sessione s; s.avvia(p, PROGRAMMA, 0, i, 6); int cambi = 0; long n = 0; while (!s.finita && n++ < 100000) cambi += s.passo(.1f, 90, .15f, 140);
    OK(cambi == (int)f.size(), "cambi %d", cambi); OK(fabs(s.sec - d) < 1.5, "%.1f/%d", s.sec, d); OK(fabs(s.metri - d * 9) < d * .03, "metri %.0f", s.metri);
  }
  { Sessione s; s.avvia(p, TEMPO, 10, 0, 6); for (int i = 0; i < 100; i++) s.passo(.1f, 0, 0, 0); OK(s.sec == 0, "non parte da fermo");
    int ev = 0; for (int i = 0; i < 6100; i++) ev += s.passo(.1f, 80, .1333f, 0); OK(ev == 1 && s.raggiunto && !s.finita, "obiettivo"); float t = s.sec;
    for (int i = 0; i < 300; i++) s.passo(.1f, 0, 0, 0); OK(s.sec - t < 3.3 && s.autoPausa(), "autopausa"); s.pausa = true; t = s.sec; s.passo(1, 80, 1, 0); OK(s.sec == t, "pausa");
    auto r = s.riepilogo(0); OK(r.rpmMed == 80 && r.kcal > 40 && r.kcal < 120, "rpm %d kcal %d", r.rpmMed, r.kcal); }
  // --- archivio ---
  char dir[] = "/tmp/spinXXXXXX"; if (!mkdtemp(dir)) return 2;
  { Archivio a(dir); a.carica(); a.imp.impulsi = 4; a.imp.ruota = false; a.imp.aImpulsi = false; strcpy(a.imp.wifi, "Casa = 2;x"); a.imp.touchOk = true; a.imp.touch[7] = 65000; OK(a.salvaImpostazioni(), "cfg"); a.utenti.push_back(p); Profilo q = p; q.id = a.nuovoId(); q.donna = true; strcpy(q.nome, "ANNA B"); a.utenti.push_back(q); OK(a.salvaUtenti(), "utenti");
    for (int i = 0; i < 205; i++) { Riepilogo r; strcpy(r.tipo, "Zona cardio"); r.sec = 600 + i; r.metri = 5432; r.quando = 1798000000 + i; r.zone[2] = 7; a.aggiungi(2, r); } }
  { Archivio a(dir); a.carica(); OK(a.imp.impulsi == 4 && !a.imp.ruota && !a.imp.aImpulsi && !strcmp(a.imp.wifi, "Casa = 2;x") && a.imp.touch[7] == 65000, "cfg"); OK(a.utenti.size() == 2 && a.utenti[1].donna && !strcmp(a.utenti[1].nome, "ANNA B"), "utenti");
    auto s = a.storico(2); OK(s.size() == 200 && s[0].sec == 804 && s[0].zone[2] == 7, "storico %d", (int)s.size()); OK(a.storico(1).empty(), "separati"); a.eliminaSessione(2, 0); OK(a.storico(2)[0].sec == 803, "elimina");
    OK(a.esporta(dir) == 2, "csv"); OK(a.esporta("/nonesiste") == -1, "csv errore"); std::string c = std::string("tail -1 ") + dir + "/ANNA_B_2.csv"; (void)!system(c.c_str()); a.eliminaUtente(2); OK(a.utenti.size() == 1 && a.storico(2).empty(), "elimina utente"); }
  printf("%d prove, %d fallite\n", fatti, falliti); return falliti ? 1 : 0;
}
