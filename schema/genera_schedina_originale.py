o=[]; a=o.append
W,H=1260,860
a(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" font-family="DejaVu Sans, Arial, sans-serif" font-size="14" fill="#18202b">')
a(f'<rect width="{W}" height="{H}" fill="#fff"/>')
def box(x,y,w,h,f="#f3f5f8",s="#5b6675"): a(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="{f}" stroke="{s}" stroke-width="1.6"/>')
def t(x,y,s,sz=14,an="start",b=0,c="#18202b"): a(f'<text x="{x}" y="{y}" font-size="{sz}" text-anchor="{an}" fill="{c}"{" font-weight=\"700\"" if b else ""}>{s}</text>')
def w(c,*p,d=0): a(f'<polyline points="{" ".join(f"{x},{y}" for x,y in p)}" fill="none" stroke="{c}" stroke-width="3" stroke-linejoin="round"{" stroke-dasharray=\"7 5\"" if d else ""}/>')
def dot(x,y,c): a(f'<circle cx="{x}" cy="{y}" r="5" fill="{c}"/>')
def pin(x,y,l,side,c="#18202b"):
    a(f'<rect x="{x-6}" y="{y-6}" width="12" height="12" fill="#fff" stroke="#18202b" stroke-width="1.6"/>')
    t(x+(-14 if side=="l" else 14),y+5,l,13,"end" if side=="l" else "start",0,c)
T="#0097a7"
R,K,G,B,V,O="#d32f2f","#222","#2e8b57","#1f6fd1","#8e44ad","#d9730d"
t(30,38,"Computer da spinning: variante con la schedina battito originale",22,b=1)
t(30,62,"Scheda ESP32-2432S028 (display 2,8\") + schedina battito originale (3 V) + sensore di pedalata + power bank",14,c="#5b6675")
# scheda
box(420,110,330,420,"#fff6d6","#b98900"); t(585,140,"SCHEDA ESP32-2432S028",16,"middle",1); t(585,160,"connettori sul retro (passo 1,25 mm)",12,"middle",0,"#5b6675")
box(630,185,120,160,"#fffdf5","#b98900"); t(690,206,"CN1",14,"middle",1)
X=750
for y,l in ((230,"3.3V"),(260,"IO27"),(290,"IO22"),(320,"GND")): pin(X,y,l,"l")
box(630,375,120,130,"#fffdf5","#b98900"); t(690,396,"P3",14,"middle",1)
for y,l in ((415,"IO21"),(440,"IO22"),(465,"IO35"),(490,"GND")): pin(X,y,l,"l","#9aa3ae" if l in("IO21","IO22") else "#18202b")
pin(420,300,"USB-C o micro","r")
# schedina originale
box(960,360,250,190,"#fdecec","#b33"); t(1085,386,"SCHEDINA BATTITO ORIGINALE",13,"middle",1)
for y,l in ((410,"piazzola 4: +"),(440,"piazzola 1: −"),(470,"piazzola 2: OUT (segnale)")): pin(960,y,l,"r")
t(974,506,"piazzola 1 = quella nel riquadro",12,b=1,c="#b33"); t(974,524,"piazzola 3 = vuota",12,c="#b33")
w(R,(756,230),(860,230),(860,410),(954,410),d=1); w(K,(756,320),(830,320)); w(K,(830,320),(830,440),(954,440),d=1); w(B,(756,465),(800,465),(800,470),(954,470),d=1)
a('<rect x="868" y="463" width="26" height="14" fill="#fff" stroke="#18202b" stroke-width="1.6"/>'); t(881,494,"R2 1 kΩ",12,"middle")
a('<path d="M915 410 V421 M904 421 H926 M904 428 H926 M915 428 V440" stroke="#18202b" stroke-width="2.4" fill="none"/>'); dot(915,410,R); dot(915,440,K); t(915,398,"C2 10 µF",12,"middle")
# reed
box(960,110,250,120,"#eaf3ff","#1f6fd1"); t(1085,136,"SENSORE DI PEDALATA",15,"middle",1); t(1085,156,"contatto reed, 2 fili, senza polarità",12,"middle",0,"#5b6675")
pin(960,185,"filo A","r"); pin(960,212,"filo B","r")
w(G,(756,260),(900,260),(900,185),(954,185)); w(K,(830,320),(830,340),(925,340),(925,212),(954,212)); dot(830,320,K)
# componenti facoltativi
a(f'<path d="M790 230 V236 M790 254 V260" stroke="{G}" stroke-width="3"/><rect x="783" y="235" width="14" height="20" fill="#fff" stroke="#18202b" stroke-width="1.6"/>'); dot(790,230,R); dot(790,260,G)
t(768,212,"R1 10 kΩ",12)
a(f'<path d="M812 260 V284 M800 284 H824 M800 291 H824 M812 291 V320" stroke="#18202b" stroke-width="2.4" fill="none"/>'); dot(812,260,G); dot(812,320,K); t(760,346,"C1 100 nF",12)
# manopole
box(960,640,250,130,"#eef8f0","#2e8b57"); t(1085,700,"MANOPOLE",15,"middle",1); t(1085,720,"connettori originali: non modificare",12,"middle",0,"#5b6675")
w(V,(1040,550),(1040,640)); w(O,(1130,550),(1130,640)); t(1030,600,"cavo 1 (2 fili)",12,"end"); t(1140,600,"cavo 2",12)
# power bank su P1
box(420,375,130,110,"#fffdf5","#b98900"); t(485,396,"P1",14,"middle",1)
for y,l,c in ((420,"VIN (5 V)","#18202b"),(445,"TX, RX","#9aa3ae"),(470,"GND","#18202b")): pin(420,y,l,"r",c)
box(40,380,220,120,"#eef0f4"); t(150,404,"POWER BANK",15,"middle",1)
pin(260,440,"rosso, 5 V","l"); pin(260,470,"nero, GND","l"); t(150,424,"cavo USB-A tagliato",12,"middle",0,"#5b6675")
w(R,(266,440),(340,440),(340,420),(414,420)); w(K,(266,470),(414,470))
t(434,250,"USB: solo per caricare",12,c="#5b6675"); t(434,266,"il firmware, con P1",12,c="#5b6675"); t(434,282,"scollegato",12,c="#5b6675")
# note
box(30,560,800,270,"#fafbfc"); t(50,588,"Da sapere prima di collegare",16,b=1)
n=["1. Usa le manopole solo con alimentazione a batteria: mai con la scheda collegata a PC o caricatore da rete.",
"2. Fili tratteggiati: riconosciuti da scritte e piste. Conferma + e − col tester prima di collegarli.",
"3. Mai USB e P1 insieme. Controlla la polarità di P1 col tester: se la inverti, la scheda si rompe.",
"4. IO27 e IO35 accettano al massimo 3,3 V: il reed va solo verso GND, mai verso 5 V.",
"5. R1 e C1 sono consigliati (cavo lungo); il firmware attiva comunque la resistenza interna.",
"6. IO21 e IO22 restano liberi. IO21 comanda la retroilluminazione: non collegarlo a nulla.",
"7. L'ordine dei piedini sui connettori va letto sulla serigrafia della scheda, non su questo disegno.",
"8. C2 vicino alla schedina, con il + verso 3.3V. R2 protegge IO35 e va in serie al segnale."]
for i,s in enumerate(n): t(50,616+i*26,s,13.5)
a('</svg>'); open('schema/schema_schedina_originale.svg','w').write("\n".join(o))
