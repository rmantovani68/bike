#include "ui.h"
#include <stdarg.h>
#include <time.h>
using namespace lgfx::fonts;

enum { NERO, PAN, PAN2, GRI, BIA, ARA, VER, BLU, GIA, ROS, SCURO, GRZ, VSC, RSC, BSC, VIO };
static const uint32_t PAL[16] = {0x0E1116, 0x1B212B, 0x303A48, 0x97A3B3, 0xF4F6F8, 0xFF7A1A, 0x35C46A, 0x3B9DFF,
                                 0xF5C542, 0xF0433A, 0x5A2E0C, 0x5E6A79, 0x14512C, 0x7A1F1A, 0x173F6B, 0xB678F0};
static const int CZ[6] = {GRZ, GRZ, BLU, VER, ARA, ROS};     // colore per zona cardiaca
static const int CU[6] = {ARA, BLU, VER, VIO, GIA, ROS};
static const char* NZ[6] = {"-", "Z1 leggera", "Z2 brucia grassi", "Z3 aerobica", "Z4 soglia", "Z5 massima"};
enum { SX, CE, DX };

void UI::tavolozza(lgfx::LGFX_Sprite& s) { s.createPalette(); for (int i = 0; i < 16; i++) s.setPaletteColor(i, PAL[i] >> 16, PAL[i] >> 8 & 255, PAL[i] & 255); }

// ---------------------------------------------------------------- elementi di base
bool UI::tap(int x, int y, int w, int h) {
  if (!in.tocco || in.tx < x || in.tx >= x + w || in.ty < y || in.ty >= y + h) return false;
  in.tocco = false; if (ar.imp.suoni) pf.suono(1800, 15); return true;
}
void UI::scritta(const char* t, int x, int y, const lgfx::IFont* f, int c, int al) {
  g.setFont(f); g.setTextColor(c);
  g.setTextDatum(al == SX ? textdatum_t::middle_left : al == CE ? textdatum_t::middle_center : textdatum_t::middle_right);
  g.drawString(t, x, y);
}
void UI::scrittaf(int x, int y, const lgfx::IFont* f, int c, int al, const char* fmt, ...) {
  char b[80]; va_list v; va_start(v, fmt); vsnprintf(b, sizeof b, fmt, v); va_end(v); scritta(b, x, y, f, c, al);
}
bool UI::tasto(int x, int y, int w, int h, const char* t, int sf, int c, const lgfx::IFont* f) {
  g.fillRoundRect(x, y, w, h, 7, sf); scritta(t, x + w / 2, y + h / 2 + 1, f ? f : &DejaVu18, c, CE); return tap(x, y, w, h);
}
bool UI::testata(const char* t) {
  g.fillRect(0, 0, 320, 34, PAN); scritta(t, 160, 18, &DejaVu18, BIA, CE);
  g.fillTriangle(12, 17, 22, 9, 22, 25, ARA); return tap(0, 0, 70, 38);
}
int UI::passi(int y, const char* nome, const char* val) {
  scritta(nome, 10, y + 15, &DejaVu12, GRI); scritta(val, 222, y + 15, &DejaVu18, BIA, CE);
  int r = 0; if (tasto(136, y, 42, 30, "-")) r = -1; if (tasto(268, y, 42, 30, "+")) r = 1; return r;
}
void UI::tastiera(const char* tit, const std::string& ini, size_t mx, Schermata torna, std::function<void(const std::string&)> ok) {
  titoloT = tit; testo = ini; testoMax = mx; tornaT = torna; okT = ok; simboli = false; minuscole = mx > 12; sch_ = TASTIERA;
}
void UI::conferma(const std::string& d, Schermata torna, std::function<void()> si) { domanda = d; tornaC = torna; siC = si; sch_ = CONFERMA; }
void UI::salvaUtente() {
  bool trovato = false; for (auto& q : ar.utenti) if (q.id == u.id) { q = u; trovato = true; }
  if (!trovato) ar.utenti.push_back(u);
  if (!ar.salvaUtenti()) avviso("Errore di salvataggio");
}
static void durataStr(char* b, size_t n, int s) { if (s >= 3600) snprintf(b, n, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60); else snprintf(b, n, "%d:%02d", s / 60, s % 60); }
static void dataStr(char* b, size_t n, int64_t t) { if (!t) { snprintf(b, n, "senza data"); return; } time_t x = t; strftime(b, n, "%d/%m/%y %H:%M", localtime(&x)); }

void UI::fotogramma(const Ingressi& i) {
  in = i; g.fillScreen(NERO);
  switch (sch_) {
    case UTENTI: dUtenti(); break; case MENU: dMenu(); break; case LIBERI: dLiberi(); break; case PROGRAMMI: dProgrammi(); break;
    case DETT_PROG: dDettProg(); break; case CORSA: dCorsa(); break; case FINE: dFine(); break; case STORICO: dStorico(); break;
    case DETT_ST: dDettSt(); break; case PROFILO: dProfilo(); break; case INTERVALLI: dIntervalli(); break; case IMPOSTA: dImposta(); break;
    case SENSORI: dSensori(); break; case WIFI: dWifi(); break; case CALIBRA: dCalibra(); break; case TASTIERA: dTastiera(); break; case CONFERMA: dConferma(); break;
  }
  prec = in.ms; impPrec = in.impulsi;
  if ((int32_t)(msgFino - in.ms) > 0) { g.fillRoundRect(20, 196, 280, 34, 8, BIA); scritta(msg.c_str(), 160, 214, &DejaVu12, NERO, CE); }
}

// ---------------------------------------------------------------- utenti e menu
void UI::dUtenti() {
  scritta("Chi pedala?", 14, 22, &DejaVu24, BIA);
  if (tasto(262, 6, 50, 32, "", PAN)) { sch_ = IMPOSTA; return; }
  for (int k = 0; k < 3; k++) { g.drawFastHLine(274, 15 + k * 7, 26, GRI); g.fillCircle(280 + k * 6, 15 + k * 7, 3, ARA); }
  const int n = ar.utenti.size();
  for (int k = 0; k < 6 && k <= n; k++) {
    const int x = 8 + (k % 3) * 103, y = 48 + (k / 3) * 95;
    g.fillRoundRect(x, y, 98, 88, 9, PAN);
    if (k < n) {
      auto& q = ar.utenti[k]; g.fillCircle(x + 49, y + 34, 23, CU[k]); char c[2] = {q.nome[0], 0};
      scritta(c, x + 49, y + 36, &DejaVu24, NERO, CE);
      scritta(q.nome, x + 49, y + 72, strlen(q.nome) > 8 ? &DejaVu9 : &DejaVu12, BIA, CE);
      if (tap(x, y, 98, 88)) { u = q; sch_ = MENU; return; }
    } else {
      g.drawCircle(x + 49, y + 34, 23, GRZ); scritta("+", x + 49, y + 35, &DejaVu24, GRI, CE); scritta("Nuovo", x + 49, y + 72, &DejaVu12, GRI, CE);
      if (tap(x, y, 98, 88)) {
        u = Profilo(); u.id = ar.nuovoId();
        tastiera("Come ti chiami?", "", 12, UTENTI, [this](const std::string& s) { snprintf(u.nome, sizeof u.nome, "%s", s.c_str()); nuovo = true; sch_ = PROFILO; });
        return;
      }
    }
  }
}
void UI::dMenu() {
  if (testata(u.nome)) { sch_ = UTENTI; return; }
  if (tasto(8, 44, 304, 58, "PEDALA", ARA, NERO, &DejaVu24)) { avvia(LIBERO, 0, 0); return; }
  if (tasto(8, 110, 148, 56, "Programmi")) { sch_ = PROGRAMMI; pag = 0; return; }
  if (tasto(164, 110, 148, 56, "Obiettivo")) { sch_ = LIBERI; return; }
  if (tasto(8, 174, 148, 56, "Storico", PAN)) { st = ar.storico(u.id); pag = 0; sch_ = STORICO; return; }
  if (tasto(164, 174, 148, 56, "Profilo", PAN)) { nuovo = false; sch_ = PROFILO; return; }
}
void UI::dLiberi() {
  if (testata("Obiettivo")) { sch_ = MENU; return; }
  char b[24]; int d;
  auto riga = [&](int y, const char* n, const char* v) { int r = 0;
    g.fillRoundRect(8, y, 304, 44, 8, PAN); scritta(n, 16, y + 23, &DejaVu12, GRI);
    if (tasto(92, y + 5, 38, 34, "-")) r = -1; scritta(v, 172, y + 23, &DejaVu18, BIA, CE); if (tasto(214, y + 5, 38, 34, "+")) r = 1;
    if (tasto(260, y + 5, 46, 34, "Via", ARA, NERO, &DejaVu12)) r = 2; return r; };
  auto lim = [](int v, int a, int c) { return v < a ? a : v > c ? c : v; };
  snprintf(b, 24, "%d min", obT); d = riga(42, "Tempo", b); if (d == 2) { avvia(TEMPO, obT, 0); return; } obT = lim(obT + 5 * d, 5, 180);
  snprintf(b, 24, "%d km", obD); d = riga(91, "Distanza", b); if (d == 2) { avvia(DISTANZA, obD, 0); return; } obD = lim(obD + d, 1, 150);
  snprintf(b, 24, "%d", obK); d = riga(140, "Calorie", b); if (d == 2) { avvia(CALORIE, obK, 0); return; } obK = lim(obK + 50 * d, 50, 2000);
  const int m = u.fcMassima(); snprintf(b, 24, "%d-%d", m * (40 + obZ * 10) / 100, m * (50 + obZ * 10) / 100);
  char z[12]; snprintf(z, 12, "Cuore Z%d", obZ); d = riga(189, z, b); if (d == 2) { avvia(ZONA, obZ, 0); return; } obZ = lim(obZ + d, 1, 5);
}
void UI::dProgrammi() {
  if (testata("Programmi")) { sch_ = MENU; return; }
  for (int k = 0; k < 4; k++) {
    int i = pag * 4 + k; if (i >= N_PROGRAMMI) break;
    int y = 40 + k * 40; g.fillRoundRect(8, y, 304, 36, 8, PAN);
    scritta(nomeProgramma(i), 16, y + 13, &DejaVu12, BIA); scritta(descrProgramma(i), 16, y + 27, &DejaVu9, GRI);
    scrittaf(302, y + 19, &DejaVu12, ARA, DX, "%d min", (durata(creaProgramma(i, u)) + 30) / 60);
    if (tap(8, y, 304, 38)) { prog = i; sch_ = DETT_PROG; return; }
  }
  if (tasto(8, 204, 304, 32, pag ? "Pagina precedente" : "Altri programmi", PAN2, BIA, &DejaVu12)) pag = !pag;
}
void UI::grafico(const std::vector<Fase>& f, int x, int y, int w, int h, float sec) {
  const float tot = durata(f); float t = 0; if (tot <= 0) return;
  for (auto& a : f) {
    int x0 = x + t / tot * w, x1 = x + (t + a.sec) / tot * w, hh = 4 + (h - 4) * a.sforzo / 10;
    int c = a.sforzo >= 7 ? ROS : a.sforzo >= 4 ? ARA : a.sforzo >= 3 ? VER : BLU;
    g.fillRect(x0, y + h - hh, x1 - x0 > 1 ? x1 - x0 - 1 : 1, hh, sec >= t + a.sec ? GRZ : c); t += a.sec;
  }
  if (sec >= 0) { int px = x + sec / tot * w; g.fillRect(px - 1, y - 3, 3, h + 3, BIA); }
}
void UI::dDettProg() {
  if (testata(nomeProgramma(prog))) { sch_ = PROGRAMMI; return; }
  auto f = creaProgramma(prog, u); char b[16]; durataStr(b, 16, durata(f));
  scritta(descrProgramma(prog), 160, 52, &DejaVu12, GRI, CE);
  if (f.empty()) scritta("Nessuna fase impostata", 160, 110, &DejaVu12, BIA, CE); else grafico(f, 12, 72, 296, 78, -1);
  scrittaf(160, 168, &DejaVu18, BIA, CE, "%s   %d fasi", b, (int)f.size());
  const bool pers = prog == N_PROGRAMMI - 1;
  if (pers && tasto(8, 184, 148, 48, "Modifica")) { sch_ = INTERVALLI; return; }
  if (!f.empty() && tasto(pers ? 164 : 8, 184, pers ? 148 : 304, 48, "INIZIA", ARA, NERO)) avvia(PROGRAMMA, 0, prog);
}
void UI::dIntervalli() {
  if (testata("I tuoi intervalli")) { salvaUtente(); sch_ = DETT_PROG; return; }
  struct V { const char* n; int* p; int a, b, s; const char* um; } v[] = {
    {"Riscaldamento", &u.riscMin, 0, 20, 1, "min"}, {"Ripetizioni", &u.ripetizioni, 1, 30, 1, "x"}, {"Lavoro", &u.lavoroSec, 10, 600, 10, "s"},
    {"Recupero", &u.recuperoSec, 0, 600, 10, "s"}, {"Defaticamento", &u.defMin, 0, 20, 1, "min"}, {"Rpm lavoro", &u.rpmLavoro, 50, 140, 5, ""}, {"Rpm recupero", &u.rpmRecupero, 40, 120, 5, ""}};
  for (int k = 0; k < 4; k++) {
    int i = sel * 4 + k; if (i >= 7) break; char b[16]; snprintf(b, 16, "%d %s", *v[i].p, v[i].um);
    int d = passi(42 + k * 38, v[i].n, b); int n = *v[i].p + d * v[i].s; if (n >= v[i].a && n <= v[i].b) *v[i].p = n;
  }
  if (tasto(8, 200, 304, 34, sel ? "Tempi" : "Cadenze e altro", PAN2, BIA, &DejaVu12)) sel = !sel;
}

// ---------------------------------------------------------------- allenamento
void UI::avvia(Modo m, int ob, int pr) { ses.avvia(u, m, ob, pr, ar.imp.metri); salvato = false; ultimoSec = -1; avvisoFc = 0; sch_ = CORSA; prec = in.ms; impPrec = in.impulsi; }
void UI::salvaSeInCorso() {
  const bool daSalvare = sch_ == FINE || (sch_ == CONFERMA && tornaC == FINE);   // finito, ma senza risposta a Salva o Scarta
  if (sch_ == CORSA) rie = ses.riepilogo(in.ora); else if (!daSalvare || salvato) return;
  if (rie.sec >= 60 && ar.aggiungi(u.id, rie)) { salvato = true; sch_ = FINE; }
}
void UI::dCorsa() {
  const float dt = (in.ms - prec) / 1000.0f; const float giri = (in.impulsi - impPrec) / ar.imp.impulsi;
  const bool ev = ses.passo(dt > 2 ? 2 : dt, in.rpm, giri, in.fc);
  if (ev && ar.imp.suoni) pf.suono(ses.finita ? 1200 : 2400, ses.finita ? 700 : 250);
  if (ev && ses.raggiunto) avviso("Obiettivo raggiunto! Continua pure");
  if (ses.finita) { rie = ses.riepilogo(in.ora); sch_ = FINE; return; }

  // battito troppo alto: avviso ogni 5 s
  const int z = in.fc ? ses.prof.zona(in.fc) : 0; const bool alta = in.fc > ses.prof.fcMassima() * 95 / 100;
  if (alta && in.ms - avvisoFc > 5000) { avvisoFc = in.ms; if (ar.imp.suoni) pf.suono(3000, 400); }

  // riga alta: tempo e pausa/fine
  char b[24]; const bool pr = ses.modo == PROGRAMMA;
  durataStr(b, 24, (int)ses.sec); scritta(b, 10, 21, &DejaVu24, BIA);
  if (!ses.pausa) { if (tasto(230, 4, 82, 34, "Pausa", PAN2, BIA, &DejaVu12)) ses.pausa = true; }

  // riquadro cadenza e riquadro cuore
  const Fase* f = pr ? &ses.fasi[ses.fase] : nullptr; int cr = BIA;
  if (f && in.rpm > 0) cr = in.rpm < f->rpmMin ? GIA : in.rpm > f->rpmMax ? ROS : VER;
  g.fillRoundRect(6, 44, 151, 82, 9, PAN); scrittaf(81, 84, &DejaVu56, cr, CE, "%d", (int)(in.rpm + 0.5f));
  scritta("RPM", 14, 116, &DejaVu9, GRI); if (f) scrittaf(150, 116, &DejaVu12, GRI, DX, "%d-%d", f->rpmMin, f->rpmMax);
  g.fillRoundRect(163, 44, 151, 82, 9, alta ? RSC : PAN);
  if (in.fc) scrittaf(238, 84, &DejaVu56, z ? CZ[z] : BIA, CE, "%d", in.fc); else scritta("--", 238, 84, &DejaVu40, GRZ, CE);
  scritta(alta ? "FC ALTA: RALLENTA" : in.fc ? NZ[z] : in.contatto ? "lettura battito..." : "mani sulle manopole", 238, 116, &DejaVu9, alta ? BIA : GRI, CE);

  // valori secondari
  const float kmh = in.rpm * ses.svil * 0.06f; const char* n[] = {"KM/H", "KM", "KCAL"}; char v[3][12];
  snprintf(v[0], 12, "%.1f", kmh); snprintf(v[1], 12, "%.2f", ses.metri / 1000); snprintf(v[2], 12, "%d", (int)(ses.kcal + 0.5f));
  for (int k = 0; k < 3; k++) { scritta(v[k], 55 + k * 105, 143, &DejaVu24, BIA, CE); scritta(n[k], 55 + k * 105, 163, &DejaVu9, GRI, CE); }

  // fascia bassa: programma, obiettivo o zona
  if (pr) {
    int resta = f->sec - (int)ses.tFase; durataStr(b, 24, resta);
    scritta(f->nome, 10, 185, &DejaVu18, BIA); scrittaf(200, 185, &DejaVu9, GRI, CE, "sforzo %d/10", f->sforzo); scritta(b, 310, 185, &DejaVu18, ARA, DX);
    if (resta <= 3 && resta > 0 && resta != ultimoSec && !ses.autoPausa() && !ses.pausa && ar.imp.suoni) pf.suono(1500, 60);
    ultimoSec = resta; grafico(ses.fasi, 10, 203, 300, 32, ses.sec);
  } else if (ses.modo == ZONA) {
    const int m = ses.prof.fcMassima(), lo = m * (40 + ses.ob * 10) / 100, hi = m * (50 + ses.ob * 10) / 100;
    const char* c = !in.fc ? "Tieni le mani sulle manopole" : in.fc < lo ? "ACCELERA" : in.fc > hi ? "RALLENTA" : "BENE COSI";
    scritta(c, 160, 192, in.fc ? &DejaVu24 : &DejaVu12, !in.fc ? GRI : in.fc < lo ? GIA : in.fc > hi ? ROS : VER, CE);
    scrittaf(160, 222, &DejaVu12, GRI, CE, "obiettivo %d-%d bpm", lo, hi);
  } else if (ses.modo != LIBERO) {
    float a = ses.avanzamento(); if (a > 1) a = 1; const char* um[] = {"", "min", "km", "kcal"};
    g.fillRoundRect(10, 198, 300, 16, 8, PAN2); if (a > 0.05f) g.fillRoundRect(10, 198, 300 * a, 16, 8, ARA);
    scrittaf(10, 184, &DejaVu12, GRI, SX, "Obiettivo %d %s", ses.ob, um[ses.modo]); scrittaf(310, 184, &DejaVu12, BIA, DX, "%d%%", (int)(a * 100));
  } else {
    scritta("Tempo nelle zone cardiache", 10, 182, &DejaVu9, GRI); int zi[5]; for (int k = 0; k < 5; k++) zi[k] = ses.zone[k]; barraZone(zi, 10, 194, 300);
  }

  if (ses.pausa) {
    g.fillRoundRect(20, 60, 280, 130, 12, BIA); scritta("In pausa", 160, 84, &DejaVu24, NERO, CE);
    if (tasto(32, 112, 124, 62, "Riprendi", VER, NERO)) ses.pausa = false;
    if (tasto(164, 112, 124, 62, "Termina", ROS, BIA)) { rie = ses.riepilogo(in.ora); sch_ = FINE; }
  } else if (ses.autoPausa()) {
    g.fillRoundRect(130, 4, 94, 34, 9, GIA); scritta(ses.sec == 0 ? "PEDALA!" : "FERMO", 177, 21, &DejaVu12, NERO, CE);
  }
}
void UI::barraZone(const int* z, int x, int y, int w) {
  int tot = 0; for (int k = 0; k < 5; k++) tot += z[k];
  g.fillRect(x, y, w, 12, PAN2); int px = x;
  for (int k = 0; k < 5; k++) {
    if (tot) { int l = (int64_t)w * z[k] / tot; g.fillRect(px, y, l, 12, CZ[k + 1]); px += l; }
    scrittaf(x + 30 + k * (w - 60) / 4, y + 24, &DejaVu9, z[k] ? BIA : GRZ, CE, "Z%d %d:%02d", k + 1, z[k] / 60, z[k] % 60);
  }
}
static void quadro(std::function<void(int, const char*, const char*)> d, const Riepilogo& r) {
  char b[24]; durataStr(b, 24, r.sec); d(0, "tempo", b); snprintf(b, 24, "%.2f", r.metri / 1000.0); d(1, "km", b); snprintf(b, 24, "%d", r.kcal); d(2, "kcal stimate", b);
  snprintf(b, 24, "%d / %d", r.rpmMed, r.rpmMax); d(3, "rpm med / max", b);
  if (r.fcMed) snprintf(b, 24, "%d / %d", r.fcMed, r.fcMax); else snprintf(b, 24, "--"); d(4, "bpm med / max", b);
  snprintf(b, 24, "%.1f", r.sec ? r.metri * 3.6 / r.sec : 0); d(5, "km/h medi", b);
}
void UI::dFine() {
  scritta(rie.tipo, 160, 18, &DejaVu18, ARA, CE);
  quadro([&](int i, const char* n, const char* v) { int x = 55 + i % 3 * 105, y = 52 + i / 3 * 48; scritta(v, x, y, &DejaVu18, BIA, CE); scritta(n, x, y + 18, &DejaVu9, GRI, CE); }, rie);
  barraZone(rie.zone, 10, 140, 300);
  if (salvato) { if (tasto(8, 186, 304, 46, "Chiudi", ARA, NERO)) sch_ = MENU; return; }
  if (tasto(8, 186, 100, 46, "Scarta", PAN2)) { conferma("Scartare questo allenamento?", FINE, [this] { sch_ = MENU; }); return; }
  if (tasto(116, 186, 196, 46, "SALVA", ARA, NERO)) { if (ar.aggiungi(u.id, rie)) { salvato = true; sch_ = MENU; avviso("Allenamento salvato"); } else avviso("Errore di salvataggio"); }
}

// ---------------------------------------------------------------- storico
void UI::dStorico() {
  if (testata("Storico")) { sch_ = MENU; return; }
  if (st.empty()) { scritta("Ancora nessun allenamento", 160, 125, &DejaVu12, GRI, CE); return; }
  int s = 0, m = 0, k = 0; for (auto& r : st) { s += r.sec; m += r.metri; k += r.kcal; }
  scrittaf(160, 47, &DejaVu12, ARA, CE, "%d uscite  %d h %02d  %d km  %d kcal", (int)st.size(), s / 3600, s / 60 % 60, m / 1000, k);
  const int np = (st.size() + 3) / 4; if (pag >= np) pag = np - 1;
  for (int j = 0; j < 4; j++) {
    int i = pag * 4 + j; if (i >= (int)st.size()) break; auto& r = st[i]; int y = 60 + j * 35; char d[20], t[16]; dataStr(d, 20, r.quando); durataStr(t, 16, r.sec);
    g.fillRoundRect(8, y, 304, 32, 7, PAN); scritta(r.tipo, 16, y + 11, &DejaVu12, BIA); scritta(d, 16, y + 24, &DejaVu9, GRI);
    scrittaf(302, y + 11, &DejaVu12, BIA, DX, "%s", t); scrittaf(302, y + 24, &DejaVu9, GRI, DX, "%.1f km  %d kcal", r.metri / 1000.0, r.kcal);
    if (tap(8, y, 304, 34)) { sel = i; sch_ = DETT_ST; return; }
  }
  if (pag > 0 && tasto(8, 204, 100, 32, "<", PAN2)) pag--;
  scrittaf(160, 220, &DejaVu12, GRI, CE, "%d / %d", pag + 1, np);
  if (pag < np - 1 && tasto(212, 204, 100, 32, ">", PAN2)) pag++;
}
void UI::dDettSt() {
  if (sel >= (int)st.size()) { sch_ = STORICO; return; }
  auto& r = st[sel]; char d[20]; dataStr(d, 20, r.quando); if (testata(d)) { sel = 0; sch_ = STORICO; return; }
  quadro([&](int i, const char* n, const char* v) { int x = 55 + i % 3 * 105, y = 58 + i / 3 * 48; scritta(v, x, y, &DejaVu18, BIA, CE); scritta(n, x, y + 18, &DejaVu9, GRI, CE); }, r);
  barraZone(r.zone, 10, 150, 300);
  if (tasto(90, 196, 140, 36, "Elimina", RSC, BIA, &DejaVu12))
    conferma("Eliminare questo allenamento?", DETT_ST, [this] { if (!ar.eliminaSessione(u.id, sel)) avviso("Errore di salvataggio"); st = ar.storico(u.id); sel = 0; sch_ = STORICO; });
}

// ---------------------------------------------------------------- profilo
void UI::dProfilo() {
  if (testata(u.nome)) { if (nuovo) { sch_ = UTENTI; } else { salvaUtente(); sch_ = MENU; } return; }
  char b[24]; auto lim = [](int v, int a, int c) { return v < a ? a : v > c ? c : v; };
  snprintf(b, 24, "%d", u.eta); u.eta = lim(u.eta + passi(42, "Eta (anni)", b), 10, 99);
  snprintf(b, 24, "%d", u.peso); u.peso = lim(u.peso + passi(78, "Peso (kg)", b), 30, 200);
  if (u.fcMax) snprintf(b, 24, "%d", u.fcMax); else snprintf(b, 24, "auto %d", u.fcMassima());
  if (int d = passi(114, "FC massima", b)) u.fcMax = lim(u.fcMassima() + d, 120, 220);
  scritta("Calcolo calorie", 10, 165, &DejaVu12, GRI);
  if (tasto(136, 150, 84, 30, "Uomo", u.donna ? PAN2 : ARA, u.donna ? BIA : NERO, &DejaVu12)) u.donna = false;
  if (tasto(226, 150, 84, 30, "Donna", u.donna ? ARA : PAN2, u.donna ? NERO : BIA, &DejaVu12)) u.donna = true;
  if (nuovo) { if (tasto(8, 192, 304, 42, "Crea profilo", ARA, NERO)) { salvaUtente(); nuovo = false; sch_ = MENU; } return; }
  if (tasto(8, 192, 96, 42, "Nome", PAN2, BIA, &DejaVu12)) { tastiera("Nome", u.nome, 12, PROFILO, [this](const std::string& s) { snprintf(u.nome, sizeof u.nome, "%s", s.c_str()); sch_ = PROFILO; }); return; }
  if (tasto(112, 192, 96, 42, "FC auto", PAN2, BIA, &DejaVu12)) u.fcMax = 0;
  if (tasto(216, 192, 96, 42, "Elimina", RSC, BIA, &DejaVu12))
    conferma(std::string("Eliminare ") + u.nome + " e lo storico?", PROFILO, [this] { ar.eliminaUtente(u.id); sch_ = UTENTI; });
}

// ---------------------------------------------------------------- impostazioni
void UI::dImposta() {
  auto& c = ar.imp; if (testata("Impostazioni")) { ar.salvaImpostazioni(); sch_ = UTENTI; return; }
  char b[24]; snprintf(b, 24, "%d%%", c.luminosita);
  if (int d = passi(40, "Schermo", b)) { int v = c.luminosita + d * 10; if (v >= 10 && v <= 100) { c.luminosita = v; pf.applicaImpostazioni(); } }
  snprintf(b, 24, "%.1f m", c.metri); if (int d = passi(74, "Metri per giro", b)) { float v = c.metri + d * 0.1f; if (v >= 1 && v <= 15) c.metri = v; }
  auto F = &DejaVu12;
  if (tasto(8, 110, 148, 38, "Prova sensori", PAN2, BIA, F)) { sch_ = SENSORI; return; }
  if (tasto(164, 110, 148, 38, "Taratura pedalata", PAN2, BIA, F)) { calImp = in.impulsi; sch_ = CALIBRA; return; }
  if (tasto(8, 153, 148, 38, "Calibra touch", PAN2, BIA, F)) { if (pf.calibraTouch()) avviso("Touch calibrato"); }
  if (tasto(164, 153, 148, 38, "Wi-Fi per data/ora", PAN2, BIA, F)) { sch_ = WIFI; return; }
  if (tasto(8, 196, 72, 38, "Esporta", PAN2, BIA, &DejaVu9)) { int n = pf.esportaSD(); avviso(n < 0 ? "SD assente o non scrivibile" : std::to_string(n) + " file CSV scritti"); }
  if (tasto(85, 196, 72, 38, c.suoni ? "Suoni: si" : "Suoni: no", PAN2, BIA, &DejaVu9)) c.suoni = !c.suoni;
  if (tasto(162, 196, 72, 38, "Colori +/-", PAN2, BIA, &DejaVu9)) { c.inverti = !c.inverti; pf.applicaImpostazioni(); }
  if (tasto(239, 196, 73, 38, "Capovolgi", PAN2, BIA, &DejaVu9)) { c.ruota = !c.ruota; pf.applicaImpostazioni(); }
}
void UI::dSensori() {
  if (testata("Prova sensori")) { sch_ = IMPOSTA; return; }
  const bool im = ar.imp.aImpulsi;
  scrittaf(10, 48, &DejaVu12, BIA, SX, "Pedale: %u impulsi", (unsigned)in.impulsi); scrittaf(310, 48, &DejaVu18, ARA, DX, "%d rpm", (int)(in.rpm + 0.5f));
  const char* st = im ? (in.disturbo ? "disturbo" : in.contatto ? "battito presente" : "nessun impulso") : in.contatto ? "segnale presente" : "nessun contatto";
  scrittaf(10, 70, &DejaVu12, BIA, SX, "Manopole: %s", st); if (in.fc) scrittaf(310, 70, &DejaVu18, ROS, DX, "%d bpm", in.fc);
  g.fillRect(8, 84, 304, 90, PAN);
  if (in.traccia && in.nTraccia > 1) {
    const int y0 = im ? 164 : 129, amp = im ? 68 : 41;   // gli impulsi partono dal basso, l'onda sta al centro
    int mx = 50; for (int i = 0; i < in.nTraccia; i++) { int a = abs(in.traccia[i]); if (a > mx) mx = a; }
    int px = 8, py = y0; for (int i = 0; i < in.nTraccia; i++) { int x = 8 + i * 303 / (in.nTraccia - 1), y = y0 - in.traccia[i] * amp / mx; if (i) g.drawLine(px, py, x, y, VER); px = x; py = y; }
  }
  if (!im) scritta("Tieni ferme le mani: devi vedere picchi regolari", 160, 186, &DejaVu9, GRI, CE);
  else if (in.disturbo) scritta("Troppi impulsi: controlla i fili OUT e GND", 160, 186, &DejaVu9, GRI, CE);
  else if (!in.battiti) scritta("Tieni ferme le mani sulle manopole per 20 secondi", 160, 186, &DejaVu9, GRI, CE);
  else scrittaf(160, 186, &DejaVu9, GRI, CE, "%u battiti, impulso %s di %.1f ms", (unsigned)in.battiti, in.positivo ? "positivo" : "negativo", in.durataUs / 1000.0f);
  if (tasto(8, 198, 304, 36, im ? "Sensore: schedina originale" : "Sensore: AD8232", PAN2, BIA, &DejaVu12)) {
    ar.imp.aImpulsi = !im; pf.applicaImpostazioni(); if (!ar.salvaImpostazioni()) avviso("Errore di salvataggio");
  }
}
void UI::dCalibra() {
  if (testata("Taratura pedalata")) { sch_ = IMPOSTA; return; }
  const uint32_t n = in.impulsi - calImp;
  scrittaf(160, 54, &DejaVu12, BIA, CE, "Fai esattamente %d giri di pedale,", calGiri); scritta("poi fermati e premi Salva.", 160, 72, &DejaVu12, BIA, CE);
  scrittaf(160, 118, &DejaVu56, ARA, CE, "%u", (unsigned)n); scrittaf(160, 160, &DejaVu12, GRI, CE, "impulsi contati  =  %.2f per giro", n / (float)calGiri);
  if (tasto(8, 186, 148, 46, "Azzera", PAN2)) calImp = in.impulsi;
  if (tasto(164, 186, 148, 46, "Salva", n >= 5 ? ARA : PAN, n >= 5 ? NERO : GRZ) && n >= 5) {
    float r = n / (float)calGiri; if (fabsf(r - roundf(r)) < 0.15f && r > 0.8f) r = roundf(r);    // 1,1 -> 1
    ar.imp.impulsi = r > 20 ? 20 : r; bool ok = ar.salvaImpostazioni(); pf.applicaImpostazioni(); sch_ = IMPOSTA; avviso(ok ? "Taratura salvata" : "Errore di salvataggio");
  }
}
void UI::dWifi() {
  auto& c = ar.imp; if (testata("Wi-Fi")) { sch_ = IMPOSTA; return; }
  scritta("Serve solo a leggere data e ora.", 160, 50, &DejaVu12, GRI, CE);
  if (tasto(8, 66, 304, 40, c.wifi[0] ? c.wifi : "Nome della rete", PAN2, BIA, &DejaVu12)) { tastiera("Nome rete", c.wifi, 32, WIFI, [this](const std::string& s) { snprintf(ar.imp.wifi, 33, "%s", s.c_str()); sch_ = WIFI; }); return; }
  if (tasto(8, 112, 304, 40, c.pass[0] ? "Password: ********" : "Password", PAN2, BIA, &DejaVu12)) { tastiera("Password", "", 63, WIFI, [this](const std::string& s) { snprintf(ar.imp.pass, 64, "%s", s.c_str()); sch_ = WIFI; }); return; }
  if (tasto(8, 158, 304, 40, "Collega", ARA, NERO)) { ar.salvaImpostazioni(); pf.collegaWifi(); }
  char d[20]; dataStr(d, 20, in.ora); scritta(in.ora ? d : pf.statoWifi(), 160, 218, &DejaVu12, BIA, CE);
}
void UI::dTastiera() {
  scritta(titoloT, 8, 13, &DejaVu12, GRI); g.fillRoundRect(8, 26, 304, 32, 6, PAN);
  std::string m = testo.size() > 22 ? testo.substr(testo.size() - 22) : testo; scritta((m + "_").c_str(), 16, 43, &DejaVu18, BIA);
  static const char* R[2][4] = {{"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"}, {"1234567890", "!@#$%^&*()", "-_=+[]{}/", ".,:;?'\""}};
  for (int r = 0; r < 4; r++) {
    const char* s = R[simboli][r]; int n = strlen(s), x0 = 160 - n * 16;
    for (int k = 0; k < n; k++) {
      char c[2] = {s[k], 0}; if (minuscole && c[0] >= 'A' && c[0] <= 'Z') c[0] += 32;
      if (tasto(x0 + k * 32 + 1, 64 + r * 34, 30, 31, c) && testo.size() < testoMax) testo += c[0];
    }
  }
  if (testoMax > 12) { if (tasto(1, 166, 44, 31, simboli ? "abc" : "#+=", PAN, BIA, &DejaVu9)) simboli = !simboli; if (tasto(275, 166, 44, 31, minuscole ? "ABC" : "abc", PAN, BIA, &DejaVu9)) minuscole = !minuscole; }
  if (tasto(4, 202, 74, 34, "Annulla", PAN, BIA, &DejaVu9)) { sch_ = tornaT; return; }
  if (tasto(82, 202, 84, 34, "spazio", PAN2, BIA, &DejaVu9) && testo.size() < testoMax && !testo.empty()) testo += ' ';
  if (tasto(170, 202, 64, 34, "Canc", PAN2, BIA, &DejaVu9) && !testo.empty()) testo.pop_back();
  if (tasto(238, 202, 78, 34, "OK", testo.empty() ? PAN : ARA, testo.empty() ? GRZ : NERO) && !testo.empty()) { auto f = okT; f(testo); }
}
void UI::dConferma() {
  scritta(domanda.c_str(), 160, 80, &DejaVu12, BIA, CE); scritta("Non si potra annullare.", 160, 104, &DejaVu12, GRI, CE);
  if (tasto(8, 150, 148, 60, "No", PAN2)) { sch_ = tornaC; return; }
  if (tasto(164, 150, 148, 60, "Si", ROS, BIA)) { auto f = siC; f(); }
}
