// Disegna sul PC le schermate reali del firmware in file PNG (serve SDL2 + LovyanGFX, vedi README)
#include <cstdio>
#include <cstdlib>
#include "../src/ui.cpp"
static std::string out; static lgfx::LGFX_Sprite* S; static Ingressi in; static UI* U;
static void foto(const char* n) { size_t l; void* d = S->createPng(&l, 0, 0, 320, 240); if (!d) { printf("png fallito %s\n", n); exit(1); } FILE* f = fopen((out + "/" + n + ".png").c_str(), "wb"); fwrite(d, 1, l, f); fclose(f); free(d); }
static void passo(int ms = 100) { in.ms += ms; U->fotogramma(in); in.tocco = false; }
static void tocca(int x, int y) { in.tocco = true; in.tx = x; in.ty = y; passo(); passo(); }
static int err = 0;
#define ATTESA(s) do { if (U->schermata() != UI::s) { printf("ERRORE r%d: attesa " #s ", trovata %d\n", __LINE__, U->schermata()); err++; } } while (0)
static void pedala(float s, float rpm, int fc) { static double g = 0; for (int i = 0; i < s * 10; i++) { g += rpm / 600; while (g >= 1) { g -= 1; in.impulsi++; } in.rpm = rpm; in.fc = fc; passo(); } }
static void scrivi(const char* t) { static const char* R[] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
  for (; *t; t++) for (int r = 0; r < 4; r++) if (const char* p = strchr(R[r], *t)) tocca(160 - (int)strlen(R[r]) * 16 + (int)(p - R[r]) * 32 + 16, 64 + r * 34 + 15); }
int main(int c, char** v) {
  out = v[1]; std::string dir = v[2]; Archivio a(dir.c_str()); a.carica(); a.imp.suoni = false; Piattaforma p; p.esportaSD = [&] { return a.esporta(dir.c_str()); };
  lgfx::LGFX_Sprite s; S = &s; s.setColorDepth(4); if (!s.createSprite(320, 240)) return 2; UI::tavolozza(s); UI u(s, a, p); U = &u; in.contatto = true;
  int16_t tr[256]; for (int i = 0; i < 256; i++) { int k = i % 45; tr[i] = k == 10 ? 600 : k == 11 ? -180 : k == 9 ? -90 : k > 22 && k < 32 ? 110 * sin((k - 22) * .31) : 0; } in.traccia = tr; in.nTraccia = 256; in.ora = 1798380000;
  passo(); ATTESA(UTENTI);
  tocca(50, 90); ATTESA(TASTIERA); scrivi("ROBERTO"); foto("tastiera"); tocca(277, 220); ATTESA(PROFILO); foto("profilo"); tocca(160, 212); ATTESA(MENU); tocca(20, 17);
  tocca(150, 90); scrivi("ANNA"); tocca(277, 220); tocca(268, 165); tocca(160, 212); ATTESA(MENU); tocca(20, 17); ATTESA(UTENTI); if (a.utenti.size() != 2 || strcmp(a.utenti[0].nome, "ROBERTO") || !a.utenti[1].donna) { puts("ERRORE utenti"); err++; }
  passo(3000); foto("utenti"); tocca(50, 90); ATTESA(MENU); foto("menu");
  tocca(80, 138); ATTESA(PROGRAMMI); foto("programmi"); tocca(100, 140); ATTESA(DETT_PROG); foto("programma"); tocca(160, 208); ATTESA(CORSA); foto("attesa");
  pedala(300, 80, 118); pedala(130, 98, 151); foto("corsa_programma"); tocca(270, 20); foto("pausa"); tocca(220, 140); ATTESA(FINE); foto("riepilogo"); tocca(210, 208); ATTESA(MENU); passo(3000);
  if (a.storico(1).size() != 1 || a.storico(1)[0].sec < 420) { puts("ERRORE storico"); err++; }
  tocca(100, 72); ATTESA(CORSA); pedala(600, 84, 139); foto("corsa_libera"); pedala(5, 90, 178); foto("fc_alta"); pedala(6, 0, 0); foto("autopausa"); u.salvaSeInCorso(); ATTESA(FINE); tocca(160, 208); ATTESA(MENU);
  tocca(230, 138); ATTESA(LIBERI); foto("obiettivi"); tocca(283, 212); ATTESA(CORSA); pedala(60, 80, 100); foto("corsa_zona"); tocca(270, 20); tocca(220, 140); tocca(50, 208); ATTESA(CONFERMA); foto("conferma"); tocca(230, 180); ATTESA(MENU);
  tocca(230, 138); tocca(283, 64); pedala(700, 85, 0); foto("corsa_tempo"); tocca(270, 20); tocca(90, 140); tocca(270, 20); tocca(220, 140); tocca(210, 208); passo(3000);
  tocca(80, 200); ATTESA(STORICO); foto("storico"); tocca(160, 75); ATTESA(DETT_ST); foto("dettaglio"); tocca(160, 212); ATTESA(CONFERMA); tocca(230, 180); ATTESA(STORICO); if (a.storico(1).size() != 2) { puts("ERRORE elimina"); err++; } tocca(20, 17);
  tocca(80, 138); tocca(160, 220); tocca(100, 140); ATTESA(DETT_PROG); foto("personalizzato"); tocca(80, 208); ATTESA(INTERVALLI); foto("intervalli"); tocca(290, 95); tocca(160, 215); foto("intervalli2"); tocca(20, 17); ATTESA(DETT_PROG); if (a.utenti[0].ripetizioni != 9) { puts("ERRORE intervalli"); err++; }
  tocca(20, 17); tocca(20, 17); tocca(20, 17); ATTESA(UTENTI); tocca(285, 20); ATTESA(IMPOSTA); foto("impostazioni"); in.fc = 83; in.rpm = 62; tocca(80, 130); ATTESA(SENSORI);
  { int16_t ti[256]; for (int i = 0; i < 256; i++) ti[i] = i % 45 == 10 ? 1000 : 0; in.traccia = ti; in.battiti = 24; in.durataUs = 1000; passo(); foto("sensori"); in.disturbo = true; in.contatto = false; in.fc = 0; passo(); foto("sensori_disturbo"); in.disturbo = false; in.contatto = true; in.fc = 83; in.traccia = tr; }
  tocca(160, 215); if (a.imp.aImpulsi) { puts("ERRORE scelta sensore"); err++; } foto("sensori_ad8232"); tocca(160, 215); if (!a.imp.aImpulsi) { puts("ERRORE scelta sensore 2"); err++; } tocca(20, 17); tocca(240, 130); ATTESA(CALIBRA); in.impulsi += 41; passo(); foto("taratura"); tocca(238, 208); ATTESA(IMPOSTA); if (a.imp.impulsi < 4 || a.imp.impulsi > 4.2) { printf("ERRORE taratura %.2f\n", a.imp.impulsi); err++; }
  passo(3000); tocca(50, 215); foto("esporta"); tocca(240, 170); ATTESA(WIFI); foto("wifi"); tocca(160, 85); ATTESA(TASTIERA); foto("tastiera_wifi");
  // sospensione: un allenamento finito e non ancora salvato non va perso; uno scartato, gia' salvato o sotto il minuto non si salva
  tocca(40, 218); ATTESA(WIFI); tocca(20, 17); tocca(20, 17); ATTESA(UTENTI); tocca(50, 90); ATTESA(MENU);
  { auto finita = [&](int sec) { tocca(100, 72); ATTESA(CORSA); pedala(sec, 80, 120); tocca(270, 20); tocca(220, 140); ATTESA(FINE); };
    auto conta = [&](size_t n, const char* q) { if (a.storico(1).size() != n) { printf("ERRORE sospensione, %s: %d allenamenti, attesi %d\n", q, (int)a.storico(1).size(), (int)n); err++; } };
    const size_t n = a.storico(1).size();
    finita(70); u.salvaSeInCorso(); conta(n + 1, "riepilogo"); u.salvaSeInCorso(); conta(n + 1, "gia' salvato"); passo(); tocca(160, 208); ATTESA(MENU);
    finita(70); tocca(50, 208); ATTESA(CONFERMA); u.salvaSeInCorso(); conta(n + 2, "domanda Scartare"); ATTESA(FINE); passo(); tocca(160, 208); ATTESA(MENU);
    finita(70); tocca(50, 208); tocca(230, 180); ATTESA(MENU); u.salvaSeInCorso(); conta(n + 2, "scartato");
    finita(30); u.salvaSeInCorso(); conta(n + 2, "sotto il minuto"); }
  // tocchi casuali: nessun blocco o accesso fuori limite (compilare con -fsanitize)
  srand(3); for (int i = 0; i < 60000; i++) { if (rand() % 3 == 0) in.impulsi++; in.rpm = rand() % 130; in.fc = rand() % 4 ? 60 + rand() % 140 : 0; in.tocco = rand() % 2; in.tx = rand() % 320; in.ty = rand() % 240; in.ms += rand() % 8000; U->fotogramma(in); }
  printf("simulazione: %d errori\n", err); return err ? 1 : 0;
}
