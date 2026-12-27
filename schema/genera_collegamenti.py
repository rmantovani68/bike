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
t(30,38,"Computer da spinning: schema dei collegamenti",22,b=1)
t(30,62,"Scheda ESP32-2432S028 (display 2,8\") + modulo ECG AD8232 + sensore di pedalata + power bank",14,c="#5b6675")
# scheda
box(420,110,330,420,"#fff6d6","#b98900"); t(585,140,"SCHEDA ESP32-2432S028",16,"middle",1); t(585,160,"connettori sul retro (passo 1,25 mm)",12,"middle",0,"#5b6675")
box(630,185,120,160,"#fffdf5","#b98900"); t(690,206,"CN1",14,"middle",1)
X=750
for y,l in ((230,"3.3V"),(260,"IO27"),(290,"IO22"),(320,"GND")): pin(X,y,l,"l")
box(630,375,120,130,"#fffdf5","#b98900"); t(690,396,"P3",14,"middle",1)
for y,l in ((415,"IO21"),(440,"IO22"),(465,"IO35"),(490,"GND")): pin(X,y,l,"l","#9aa3ae" if l in("IO21","IO22") else "#18202b")
pin(420,300,"USB-C o micro","r")
# ad8232
box(960,360,190,250,"#fdecec","#b33"); t(1055,386,"MODULO AD8232",15,"middle",1)
for y,l in ((410,"3.3V"),(440,"GND"),(470,"OUTPUT"),(500,"LO-  libero"),(525,"LO+  libero"),(550,"SDN  libero")): pin(960,y,l,"r","#9aa3ae" if "libero" in l else "#18202b")
for y,l in ((440,"RA"),(490,"LA"),(540,"RL")): pin(1150,y,l,"l")
# alimentazione dal CN1
w(R,(756,230),(860,230),(860,410),(954,410)); w(K,(756,320),(830,320),(830,440),(954,440)); w(B,(756,465),(800,465),(800,470),(954,470))
# reed
box(960,110,250,120,"#eaf3ff","#1f6fd1"); t(1085,136,"SENSORE DI PEDALATA",15,"middle",1); t(1085,156,"contatto reed, 2 fili, senza polarità",12,"middle",0,"#5b6675")
pin(960,185,"filo A","r"); pin(960,212,"filo B","r")
w(G,(756,260),(900,260),(900,185),(954,185)); w(K,(830,320),(830,340),(925,340),(925,212),(954,212)); dot(830,320,K)
# componenti facoltativi
a(f'<path d="M790 230 V236 M790 254 V260" stroke="{G}" stroke-width="3"/><rect x="783" y="235" width="14" height="20" fill="#fff" stroke="#18202b" stroke-width="1.6"/>'); dot(790,230,R); dot(790,260,G)
t(768,212,"R1 10 kΩ",12)
a(f'<path d="M812 260 V284 M800 284 H824 M800 291 H824 M812 291 V320" stroke="#18202b" stroke-width="2.4" fill="none"/>'); dot(812,260,G); dot(812,320,K); t(760,346,"C1 100 nF",12)
# manopole: due cavi da 2 fili
box(960,640,250,195,"#eef8f0","#2e8b57"); t(1085,664,"MANOPOLE",15,"middle",1); t(1085,682,"2 cavi da 2 fili",12,"middle",0,"#5b6675")
for y,l in ((708,"destra, filo 1"),(736,"destra, filo 2"),(776,"sinistra, filo 1"),(804,"sinistra, filo 2")): pin(1204,y,l,"l")
w(V,(1156,440),(1228,440),(1228,708),(1210,708)); w(O,(1156,490),(1220,490),(1220,776),(1210,776))
w(T,(1156,540),(1240,540),(1240,804),(1210,804)); w(T,(1240,736),(1210,736)); dot(1240,736,T)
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
"2. Un filo della mano destra va su RA, uno della sinistra su LA; gli altri due vanno insieme su RL.",
"3. Mai USB e P1 insieme. Controlla la polarità di P1 col tester: se la inverti, la scheda si rompe.",
"4. IO27 e IO35 accettano al massimo 3,3 V: il reed va solo verso GND, mai verso 5 V.",
"5. R1 e C1 sono consigliati (cavo lungo); il firmware attiva comunque la resistenza interna.",
"6. IO21 e IO22 restano liberi. IO21 comanda la retroilluminazione: non collegarlo a nulla.",
"7. L'ordine dei piedini sui connettori va letto sulla serigrafia della scheda, non su questo disegno.",
"8. Tieni i fili RA/LA/RL corti, intrecciati e lontani dall'antenna dell'ESP32."]
for i,s in enumerate(n): t(50,616+i*26,s,13.5)
a('</svg>'); open('schema/schema_collegamenti.svg','w').write("\n".join(o))
