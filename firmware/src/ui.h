#pragma once
// Interfaccia 320x240: ogni fotogramma ridisegna la schermata e gestisce il tocco.
#include <LovyanGFX.hpp>
#include <functional>
#include "archivio.h"

struct Ingressi {
  uint32_t ms = 0; bool tocco = false; int tx = 0, ty = 0;     // tocco = appena premuto
  float rpm = 0; uint32_t impulsi = 0; int fc = 0; bool contatto = false;
  const int16_t* traccia = nullptr; int nTraccia = 0;
  uint32_t battiti = 0, durataUs = 0; bool positivo = true, disturbo = false;   // solo con la lettura a impulsi
  int64_t ora = 0;                                              // epoch, 0 se sconosciuta
};
// Operazioni che dipendono dall'hardware
struct Piattaforma {
  std::function<void(int hz, int ms)> suono = [](int, int) {};
  std::function<void()> applicaImpostazioni = [] {};
  std::function<bool()> calibraTouch = [] { return false; };
  std::function<int()> esportaSD = [] { return -1; };           // file scritti, -1 errore
  std::function<void()> collegaWifi = [] {};
  std::function<const char*()> statoWifi = [] { return ""; };
};

class UI {
 public:
  UI(lgfx::LovyanGFX& g, Archivio& a, Piattaforma& p) : g(g), ar(a), pf(p) {}
  static void tavolozza(lgfx::LGFX_Sprite& s);
  void fotogramma(const Ingressi& in);
  bool inAllenamento() const { return sch_ == CORSA && !ses.pausa && !ses.autoPausa(); }
  void salvaSeInCorso();            // prima della sospensione: salva anche un allenamento finito e non ancora salvato
  enum Schermata { UTENTI, MENU, LIBERI, PROGRAMMI, DETT_PROG, CORSA, FINE, STORICO, DETT_ST, PROFILO, INTERVALLI, IMPOSTA, SENSORI, WIFI, CALIBRA, TASTIERA, CONFERMA };
  Schermata schermata() const { return sch_; }
  Sessione ses;

 private:
  lgfx::LovyanGFX& g; Archivio& ar; Piattaforma& pf; Ingressi in;
  Schermata sch_ = UTENTI; Profilo u; bool nuovo = false;
  uint32_t prec = 0, impPrec = 0; int prog = 0, pag = 0, sel = 0, ultimoSec = -1; uint32_t avvisoFc = 0;
  int obT = 30, obD = 10, obK = 300, obZ = 2;
  std::vector<Riepilogo> st; Riepilogo rie; bool salvato = false;
  std::string msg; uint32_t msgFino = 0;
  uint32_t calImp = 0; int calGiri = 10;
  std::string testo; size_t testoMax = 12; const char* titoloT = ""; std::function<void(const std::string&)> okT; Schermata tornaT = UTENTI; bool simboli = false, minuscole = false;
  std::string domanda; std::function<void()> siC; Schermata tornaC = UTENTI;

  bool tap(int x, int y, int w, int h);
  bool tasto(int x, int y, int w, int h, const char* t, int sfondo = 2, int colore = 4, const lgfx::IFont* f = nullptr);
  void scritta(const char* t, int x, int y, const lgfx::IFont* f, int c, int allinea = 0);
  void scrittaf(int x, int y, const lgfx::IFont* f, int c, int al, const char* fmt, ...) __attribute__((format(printf, 7, 8)));
  bool testata(const char* t);      // true = premuto Indietro
  int passi(int y, const char* nome, const char* val);   // riga con - e +, ritorna -1/0/+1
  void avviso(const std::string& s) { msg = s; msgFino = in.ms + 2500; }
  void tastiera(const char* tit, const std::string& ini, size_t mx, Schermata torna, std::function<void(const std::string&)> ok);
  void conferma(const std::string& d, Schermata torna, std::function<void()> si);
  void avvia(Modo m, int ob, int pr);
  void grafico(const std::vector<Fase>& f, int x, int y, int w, int h, float sec);
  void barraZone(const int* z, int x, int y, int w);
  void salvaUtente();
  void dUtenti(); void dMenu(); void dLiberi(); void dProgrammi(); void dDettProg(); void dCorsa(); void dFine(); void dStorico(); void dDettSt();
  void dProfilo(); void dIntervalli(); void dImposta(); void dSensori(); void dWifi(); void dCalibra(); void dTastiera(); void dConferma();
};
