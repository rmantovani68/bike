#pragma once
// Salvataggio su file di testo (LittleFS sul dispositivo, cartella normale sul PC).
#include "allenamento.h"
#include <stdio.h>
#include <string>
#include <vector>

struct Impostazioni {
  float impulsi = 1;            // impulsi del sensore per ogni giro di pedali
  float metri = 6.0f;           // metri "percorsi" per ogni giro di pedali
  int luminosita = 80; bool suoni = true, inverti = false;
  bool ruota = true;            // scheda capovolta, come montata nel case originale
  bool aImpulsi = true;         // battito: true = schedina originale, false = AD8232
  bool touchOk = false; uint16_t touch[8] = {};
  char wifi[33] = "", pass[64] = "";
};

class Archivio {
 public:
  static constexpr int MAX_UTENTI = 6, MAX_STORICO = 200;
  explicit Archivio(const char* radice) : r_(radice) {}
  Impostazioni imp; std::vector<Profilo> utenti;
  bool erroreScrittura = false;

  void carica() {
    if (FILE* f = fopen(p("/cfg.txt").c_str(), "r")) {
      char l[128];
      while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\r\n")] = 0; char* v = strchr(l, '='); if (!v) continue; *v++ = 0;
        std::string k = l;
        if (k == "impulsi") imp.impulsi = lim(atof(v), 0.1, 20); else if (k == "metri") imp.metri = lim(atof(v), 1, 15);
        else if (k == "lum") imp.luminosita = lim(atoi(v), 10, 100); else if (k == "suoni") imp.suoni = atoi(v);
        else if (k == "inverti") imp.inverti = atoi(v); else if (k == "ruota") imp.ruota = atoi(v); else if (k == "aimpulsi") imp.aImpulsi = atoi(v);
        else if (k == "wifi") snprintf(imp.wifi, sizeof imp.wifi, "%s", v); else if (k == "pass") snprintf(imp.pass, sizeof imp.pass, "%s", v);
        else if (k == "touch") { unsigned t[8]; if (sscanf(v, "%u,%u,%u,%u,%u,%u,%u,%u", t, t+1, t+2, t+3, t+4, t+5, t+6, t+7) == 8) { for (int i = 0; i < 8; i++) imp.touch[i] = t[i]; imp.touchOk = true; } }
      }
      fclose(f);
    }
    utenti.clear();
    if (FILE* f = fopen(p("/utenti.txt").c_str(), "r")) {
      char l[160];
      while (fgets(l, sizeof l, f) && (int)utenti.size() < MAX_UTENTI) {
        Profilo q; int d;
        if (sscanf(l, "%d;%12[^;];%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d", &q.id, q.nome, &q.eta, &q.peso, &d, &q.fcMax, &q.riscMin, &q.ripetizioni,
                   &q.lavoroSec, &q.recuperoSec, &q.defMin, &q.rpmLavoro, &q.rpmRecupero) == 13) { q.donna = d; utenti.push_back(q); }
      }
      fclose(f);
    }
  }
  bool salvaImpostazioni() {
    return scrivi("/cfg.txt", [&](FILE* f) {
      fprintf(f, "impulsi=%.3f\nmetri=%.2f\nlum=%d\nsuoni=%d\ninverti=%d\nruota=%d\naimpulsi=%d\nwifi=%s\npass=%s\n", imp.impulsi, imp.metri, imp.luminosita, imp.suoni, imp.inverti, imp.ruota, imp.aImpulsi, imp.wifi, imp.pass);
      if (imp.touchOk) { auto t = imp.touch; fprintf(f, "touch=%u,%u,%u,%u,%u,%u,%u,%u\n", t[0], t[1], t[2], t[3], t[4], t[5], t[6], t[7]); }
    });
  }
  bool salvaUtenti() {
    return scrivi("/utenti.txt", [&](FILE* f) {
      for (auto& q : utenti) fprintf(f, "%d;%s;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d\n", q.id, q.nome, q.eta, q.peso, q.donna, q.fcMax, q.riscMin, q.ripetizioni,
                                     q.lavoroSec, q.recuperoSec, q.defMin, q.rpmLavoro, q.rpmRecupero);
    });
  }
  int nuovoId() const { int m = 0; for (auto& u : utenti) if (u.id > m) m = u.id; return m + 1; }
  void eliminaUtente(int id) {
    for (size_t i = 0; i < utenti.size(); i++) if (utenti[i].id == id) { utenti.erase(utenti.begin() + i); break; }
    if (salvaUtenti()) remove(fs(id).c_str());
  }
  // piu' recente per primo
  std::vector<Riepilogo> storico(int id) const {
    std::vector<Riepilogo> v;
    if (FILE* f = fopen(fs(id).c_str(), "r")) {
      char l[160];
      while (fgets(l, sizeof l, f)) {
        Riepilogo r; long long q;
        if (sscanf(l, "%lld;%19[^;];%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d", &q, r.tipo, &r.sec, &r.metri, &r.kcal, &r.rpmMed, &r.rpmMax, &r.fcMed, &r.fcMax,
                   r.zone, r.zone + 1, r.zone + 2, r.zone + 3, r.zone + 4) == 14) { r.quando = q; v.insert(v.begin(), r); }
      }
      fclose(f);
    }
    return v;
  }
  bool aggiungi(int id, const Riepilogo& r) {
    auto v = storico(id); v.insert(v.begin(), r); if ((int)v.size() > MAX_STORICO) v.resize(MAX_STORICO);
    return scriviStorico(id, v);
  }
  bool eliminaSessione(int id, int i) { auto v = storico(id); if (i < 0 || i >= (int)v.size()) return false; v.erase(v.begin() + i); return scriviStorico(id, v); }

  // CSV leggibile da Excel/LibreOffice in italiano; ritorna i file scritti, -1 se errore
  int esporta(const char* dest) const {
    int n = 0;
    for (auto& u : utenti) {
      std::string nome = std::string(dest) + "/" + u.nome + "_" + std::to_string(u.id) + ".csv";
      for (size_t i = strlen(dest) + 1; i < nome.size(); i++) if (nome[i] == ' ') nome[i] = '_';
      FILE* f = fopen(nome.c_str(), "w"); if (!f) return -1;
      fprintf(f, "data;tipo;minuti;km;kcal;rpm_media;rpm_max;fc_media;fc_max;z1_sec;z2_sec;z3_sec;z4_sec;z5_sec\n");
      auto v = storico(u.id);
      for (auto it = v.rbegin(); it != v.rend(); ++it) {
        char d[20] = ""; if (it->quando) { time_t t = it->quando; strftime(d, sizeof d, "%Y-%m-%d %H:%M", localtime(&t)); }
        fprintf(f, "%s;%s;%d,%d;%d,%02d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d\n", d, it->tipo, it->sec / 60, it->sec % 60 / 6, it->metri / 1000, it->metri % 1000 / 10,
                it->kcal, it->rpmMed, it->rpmMax, it->fcMed, it->fcMax, it->zone[0], it->zone[1], it->zone[2], it->zone[3], it->zone[4]);
      }
      if (ferror(f) | fclose(f)) return -1;
      n++;
    }
    return n;
  }

 private:
  static double lim(double v, double a, double b) { return !(v >= a) ? a : v > b ? b : v; }
  std::string p(const char* n) const { return r_ + n; }
  std::string fs(int id) const { return r_ + "/s" + std::to_string(id) + ".txt"; }
  bool scriviStorico(int id, const std::vector<Riepilogo>& v) {
    std::string n = "/s" + std::to_string(id) + ".txt";
    return scrivi(n.c_str(), [&](FILE* f) {
      for (auto r = v.rbegin(); r != v.rend(); ++r)
        fprintf(f, "%lld;%s;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d\n", (long long)r->quando, r->tipo, r->sec, r->metri, r->kcal, r->rpmMed, r->rpmMax, r->fcMed, r->fcMax,
                r->zone[0], r->zone[1], r->zone[2], r->zone[3], r->zone[4]);
    });
  }
  // scrive su un file temporaneo e poi lo rinomina: se manca corrente resta la copia vecchia
  template <class F> bool scrivi(const char* nome, F corpo) {
    std::string tmp = p("/tmp.txt"); FILE* f = fopen(tmp.c_str(), "w");
    bool ok = f; if (f) { corpo(f); ok = !ferror(f); if (fclose(f)) ok = false; }
    if (ok) ok = rename(tmp.c_str(), p(nome).c_str()) == 0;
    erroreScrittura = !ok; return ok;
  }
  std::string r_;
};
