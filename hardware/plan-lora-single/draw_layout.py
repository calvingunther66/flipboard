"""Draws layout-top.png (front) and layout-solder.png (back, mirrored).

The perfboard's LONG edge is on the Flipper. Internally a hole is (col, row):
col 1..54 from the left seen from the front, row 1..33 up from the Flipper edge.
The drawings name columns by the letters printed on the board, which run left
to right from the front: 1st A is col 1, 3rd B is col 54.

Pins, wires and routes live in one table. The asserts fail if a wire does not
touch the pins it names.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
OUT=Path(__file__).resolve().parent
F="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"; FB=F.replace("Sans.","Sans-Bold.")
ft=lambda n,b=False: ImageFont.truetype(FB if b else F,int(n))
COLS,ROWS=54,33
L=["3V3","3V3","RST","4","5","6","7","15","16","17","18","8","3","46","9","10","11","12","13","14","5V","GND"]
R=["GND","TX","RX","1","2","42","41","40","39","38","37","36","35","0","45","48","47","21","20","19","GND","GND"]
J3=["GND","3V3","3V3","37","46","45","42","41","40","39","38","1","2","3","4","5","6","7"]
J2=["GND","5V","Ve","Ve","44","43","RST","0","36","35","34","33","47","48","26","21","20","19"]
FL=["5V","PA7","PA6","PA4","PB3","PB2","PC3","GND","3V3","SWC","GND","SIO","TX","RX","PC1","PC0","PB14","GND"]
AC,BC=1,45            # left pin column of each ESP32
LC,LTOP,LBOT=19,25,17 # LoRa: first column, J3 row, J2 row (as built)
FC=15                 # Flipper pin 1
pins={}
for b,c in (("A",AC),("B",BC)):
    for i in range(22): pins[b,"L",i+1]=(c,33-i,L[i]); pins[b,"R",i+1]=(c+9,33-i,R[i])
for i in range(18): pins["LoRa","J2",i+1]=(LC+i,LBOT,J2[i]); pins["LoRa","J3",i+1]=(LC+i,LTOP,J3[i])
for n in range(1,19): pins["F","",n]=(FC-1+n+(0 if n<=8 else 6),1,FL[n-1])
# The cut strips, as built: legs with no board pin in them, and the one board pin with no leg
SPARE=[(18,17),(45,11),(45,10)]; NOLEG=("A","L",22)
P=lambda b,h,n: pins[b,h,n][:2]
W=[ # signal wires, numbered 3 to 10 (1 and 2 were the old jumper wiring): number, colour, text, pins touched (key, label), route
(3,"#d97706","Flipper pin 13 (TX) to A GPIO16",[("F","",13,"TX"),("A","L",9,"16")],[(33,1),(33,5),(13,5),(13,24.5),(1.5,24.5),(1,25)]),
(4,"#2563eb","A GPIO15 to Flipper pin 14 (RX)",[("A","L",8,"15"),("F","",14,"RX")],[(1,26),(1.5,25.5),(14,25.5),(14,6.5),(34,6.5),(34,1)]),
(5,"#7c3aed","A GPIO1 to B GPIO18",[("A","R",4,"1"),("B","L",11,"18")],[(10,30),(40,30),(40,23),(45,23)]),
(6,"#0f9f92","B GPIO17 to A GPIO2",[("B","L",10,"17"),("A","R",5,"2")],[(45,24),(39,24),(39,29),(10,29)]),
(7,"#db2777","A GPIO6 to LoRa GPIO5",[("A","L",6,"6"),("LoRa","J3",16,"5")],[(1,28),(1.5,27.5),(34,27.5),(34,25)]),
(8,"#0ea5e9","LoRa GPIO4 to A GPIO7",[("LoRa","J3",15,"4"),("A","L",7,"7")],[(33,25),(33,26.5),(1.5,26.5),(1,27)]),
(9,"#a16207","B GPIO6 to LoRa GPIO7",[("B","L",6,"6"),("LoRa","J3",18,"7")],[(45,28),(36,28),(36,25)]),
(10,"#65a30d","LoRa GPIO6 to B GPIO7",[("LoRa","J3",17,"6"),("B","L",7,"7")],[(35,25),(35,26.5),(44.5,26.5),(45,27)]),
]
GND=[("F","",8),("F","",11),("F","",18),("A","R",22),("B","L",22),("LoRa","J2",1)]
GR=[ # ground, as hops from leg to leg so no joint sits in the middle of a wire
[(45,12),(46,11),(46,3),(38,3),(38,1)],
[(38,1),(37.5,2),(31.5,2),(31,1)],
[(31,1),(30.5,2),(22.5,2),(22,1)],
[(22,1),(22,3),(18,3),(18,16),(19,17)],
[(19,17),(19,11),(10.5,11),(10,12)]]
V5=[("F","",1),("LoRa","J2",2),("B","L",21),("A","L",21)]; RED="#dc2626"
VR=[ # 5V from Flipper pin 1 to all three boards, also leg to leg
[(15,1),(15,2),(20,2),(20,17)],
[(20,17),(21,16),(21,10),(44,10),(44,13),(45,13)],
[(15,1),(14.5,2),(2,2),(2,12),(1,13)]]
for rs,net,name in ((GR,GND,"GND"),(VR,V5,"5V")):
    ends=[tuple(p) for r in rs for p in (r[0],r[-1])]; legs={P(*k) for k in net}
    assert set(ends)==legs and all(pins[k][2]==name for k in net) and max(map(ends.count,ends))<=2 and len(rs)==len(net)-1
    seen={ends[0]}
    for _ in rs: seen|={q for r in rs for q in (tuple(r[0]),tuple(r[-1])) if {tuple(r[0]),tuple(r[-1])}&seen}
    assert seen==legs,name   # one connected net
for n,c,t,e,r in W:
    assert P(*e[0][:3])==r[0] and P(*e[-1][:3])==r[-1],n
    for k in e: assert P(*k[:3]) in r and pins[k[:3]][2]==k[3],(n,k)
sp=[v[:2] for v in pins.values()]; assert len(sp)==len(set(sp)) and all(1<=c<=COLS and 1<=r<=ROWS for c,r in sp)
used={k[:3]:(c,n) for n,c,t,e,r in W for k in e}; used.update({k:("#111111","G") for k in GND}); used.update({k:(RED,"5V") for k in V5})
# no wire may run over a pin it does not belong to
def on(p,a,b): return min(a[0],b[0])<=p[0]<=max(a[0],b[0]) and min(a[1],b[1])<=p[1]<=max(a[1],b[1]) and (b[0]-a[0])*(p[1]-a[1])==(b[1]-a[1])*(p[0]-a[0])
for own,rs in [({P(*k[:3]) for k in e},[r]) for n,c,t,e,r in W]+[({P(*k) for k in GND},GR),({P(*k) for k in V5},VR)]:
    for r in rs:
        for a,b in zip(r,r[1:]):
            for p in sp+SPARE: assert p in own or not on(p,a,b),(own,p)
ORD=("1st","2nd","3rd"); BAND=("#1d4ed8","#b45309","#7e22ce")
def cl(c): t=c-1; return chr(65+t%26),t//26
def cn(c): a,b=cl(c); return f"{ORD[b]} {a}"
assert [cn(c) for c in (1,26,27,52,53,54)]==["1st A","1st Z","2nd A","2nd Z","3rd A","3rd B"]
S=36; MX,MY=7.7/2.54,4.36/2.54; mm=S/2.54; BG="#fbfaf7"; GRN="#1f6b43"
BW,BH=S*(53+2*MX),S*(32+2*MY); OX,OY=120,250
def board(mirror,title,sub,extra):
    im=Image.new("RGB",(int(BW)+240,int(OY+BH+extra)),BG); d=ImageDraw.Draw(im)
    X=lambda c: OX+S*(MX+((54-c) if mirror else (c-1))); Y=lambda r: OY+S*(MY+33-r)
    d.text((40,22),title,font=ft(42,True),fill="#111")
    for i,s in enumerate(sub): d.text((40,84+i*34),s,font=ft(25),fill="#333")
    d.rounded_rectangle((OX,OY,OX+BW,OY+BH),12,fill=GRN,outline="#0f3d25",width=3)
    for xx in (OX+22,OX+BW-22-58):
        for i in range(30): y=Y(2.5+i); d.rounded_rectangle((xx,y-9,xx+58,y+9),8,fill="#cfd8d3")
    for y in (Y(1),Y(33)):
        for x in (OX+48,OX+BW-48): d.ellipse((x-19,y-19,x+19,y+19),fill=BG)
    for c in range(1,55):
        for r in range(1,34): x,y=X(c),Y(r); d.ellipse((x-8,y-8,x+8,y+8),fill="#d9c79a"); d.ellipse((x-4,y-4,x+4,y+4),fill="#173f2a")
        a,b=cl(c); d.text((X(c),OY-18),a,font=ft(22,True),fill=BAND[b],anchor="mm")
        if mirror: d.text((X(c),OY+BH+18),a,font=ft(22,True),fill=BAND[b],anchor="mm")
    for b,(hi,lo) in enumerate(((1,26),(27,52),(53,54))):
        x0,x1=sorted((X(hi),X(lo)))
        for y,ty in ((OY-36,OY-56),)+(((OY+BH+36,OY+BH+56),) if mirror else ()):
            d.line((x0-14,y,x1+14,y),fill=BAND[b],width=5)
            d.text(((x0+x1)/2,ty),("1st A to Z","2nd A to Z","3rd")[b],font=ft(23,True),fill=BAND[b],anchor="mm")
    for r in range(1,34):
        b=r%5==0 or r==1
        for x in (OX-24,OX+BW+24): d.text((x,Y(r)),str(r),font=ft(21 if b else 16,b),fill="#111",anchor="mm")
    return im,d,X,Y
def pin(d,x,y,key):
    if key in used:
        c,n=used[key]; d.ellipse((x-15,y-15,x+15,y+15),fill=c,outline="white",width=3); d.text((x,y),str(n),font=ft(16,True),fill="white",anchor="mm")
    else: d.ellipse((x-8,y-8,x+8,y+8),fill="#e5e7eb",outline="#111")
def lab(d,x,y,s,n,c="white",a="mm"): d.text((x,y),s,font=ft(n,True),fill=c,anchor=a,stroke_width=5,stroke_fill=GRN)

# ---------- front
im,d,X,Y=board(False,"Placement: assembled, seen from the front",["Flipper screen facing you, long edge of the perfboard on the Flipper. Letters run A to Z left to right.","Count rows up from the Flipper. Both ESP32s: USB-C DOWN, antenna socket UP. LoRa: USB-C LEFT."],790)
def esp(b,c0):
    x0,x1=X(c0)-S*.5,X(c0+9)+S*.5; y0,y1=Y(33)-1.2*mm,Y(12)+8.2*mm
    d.rounded_rectangle((x0,y0,x1,y1),10,fill="#141416",outline="#fde68a",width=4)
    d.rectangle((X(c0+1.5),y0+6,X(c0+7.5),y0+S*6.6),fill="#b8bdc4"); d.rectangle((X(c0+5.9),y0+6,X(c0+7.5),y0+S*1.7),fill="#141416")
    ux,uy=X(c0+6.8),y0+S*.95; d.ellipse((ux-13,uy-13,ux+13,uy+13),fill="#e0a81c",outline="#111",width=2); d.text((ux-26,uy+44),"antenna",font=ft(16,True),fill="#111",anchor="mm")
    for a in (1.9,6.4): d.rounded_rectangle((X(c0+a-1.45)+S*.35,Y(12)+S*1.9,X(c0+a+1.45)+S*.1,Y(12)+10*mm),6,fill="#d1d5db",outline="#6b7280")
    for y,s,n,c in ((21,"ESP32-S3",30,"white"),(19,b,64,"#fde68a"),(16.4,f"{cn(c0)} and {cn(c0+9)}",20,"white"),(15.4,"rows 12 to 33",20,"white"),(11.2,"USB-C down",17,"white")):
        d.text((X(c0+4.5),Y(y)),s,font=ft(n,True),fill=c,anchor="mm")
    for h,c,s in (("L",c0,1),("R",c0+9,-1)):
        for i in range(1,23):
            x,y=X(c),Y(34-i); k=(b,h,i); pin(d,x,y,k)
            d.text((x+s*22,y),pins[k][2],font=ft(16 if k in used else 13,k in used),fill="#fde68a" if k in used else "#c7cbd1",anchor="lm" if s>0 else "rm")
esp("A",AC); esp("B",BC)
x0,x1=X(LC)-2.7*mm,X(LC+17)+2.0*mm; y0,y1=Y(LTOP)-1.32*mm,Y(LBOT)+1.32*mm; m=(LTOP+LBOT)/2
d.polygon([(x1,Y(m+2.1)),(x1+S*.9,Y(m+1.2)),(x1+S*.9,Y(m-1.7)),(x1,Y(m-2.5))],fill="#f4f4f5",outline="#fde68a")
d.rounded_rectangle((x0,y0,x1,y1),10,fill="#f4f4f5",outline="#b45309",width=4)
d.rounded_rectangle((x0-10,Y(m+1.7),x0+S*2.8,Y(m-1.7)),6,fill="#9ca3af",outline="#374151"); d.text((x0+S*1.3,Y(m)),"USB-C",font=ft(17,True),fill="#111",anchor="mm")
d.rectangle((X(LC+4.7),Y(m+2.8),X(LC+17.3),Y(m-2.8)),fill="#0b1220")
for dy,s,n,c in ((1.2,"LoRa32 V3 screen",26,"#93c5fd"),(-.1,f"{cn(LC)} to {cn(LC+17)}",21,"white"),(-1.1,f"rows {LBOT} and {LTOP}",21,"white")): d.text((X(LC+11),Y(m+dy)),s,font=ft(n,True),fill=c,anchor="mm")
ux,uy=x1+S*.45,Y(m-.25); d.ellipse((ux-11,uy-11,ux+11,uy+11),fill="#e0a81c",outline="#111",width=2)
for i in range(1,19):
    for h,r,dy in (("J3",LTOP,24),("J2",LBOT,-24)):
        k=("LoRa",h,i); x,y=X(LC-1+i),Y(r); pin(d,x,y,k); d.text((x,y+dy),pins[k][2],font=ft(15 if k in used else 11,k in used),fill="#b45309" if k in used else "#555",anchor="mm")
for a,b_ in ((1,8),(9,18)): d.rounded_rectangle((X(P("F","",a)[0])-S*.5,Y(1)-S*.5,X(P("F","",b_)[0])+S*.5,Y(1)+S*.5),5,fill="#0b0f19",outline="#fde68a",width=3)
for n in range(1,19):
    k=("F","",n); x=X(P(*k)[0]); pin(d,x,Y(1),k)
    d.text((x,Y(1)-S*.5-15),str(n),font=ft(16,True),fill="#fff",anchor="mm",stroke_width=4,stroke_fill=GRN); d.text((x,Y(1)-S*.5-36),FL[n-1],font=ft(13,k in used),fill="#fde68a" if k in used else "#cde8d8",anchor="mm",stroke_width=4,stroke_fill=GRN)
lab(d,X(26.5),Y(4),f"Flipper header, row 1: pin 1 in {cn(FC)}, pin 18 in {cn(P('F','',18)[0])}",22)
lab(d,X(26.5),Y(10),"Flipper pin 1 (5V) powers all three boards",22,"#fde68a")
lab(d,X(26.5),Y(8.9),"No USB cable in any board while it is seated here",20)
for c,t in ((14,"2.4 GHz (A)"),(27,"915 MHz (LoRa)"),(41,"2.4 GHz (B)")):
    for cc in (c-2,c+2):
        for rr in (31,33): d.ellipse((X(cc)-14,Y(rr)-14,X(cc)+14,Y(rr)+14),outline="#f472b6",width=4)
    lab(d,X(c),Y(32),t,14,"#fbcfe8")
fx=X(FC)-23*mm; fy=OY+BH+4; fw,fh=100*mm,40*mm
d.polygon([(fx,fy+26*mm),(fx+16*mm,fy),(fx+88*mm,fy),(fx+fw,fy+12*mm),(fx+fw,fy+fh-10),(fx+fw-10,fy+fh),(fx+10*mm,fy+fh)],fill="#f1f1f1",outline="#6b7280",width=4)
d.rounded_rectangle((fx+24*mm,fy+6*mm,fx+62*mm,fy+29*mm),18,fill="#ff8c29",outline="#374151",width=4); d.text((fx+43*mm,fy+15*mm),"Flipper Zero",font=ft(34,True),fill="#111",anchor="mm"); d.text((fx+43*mm,fy+19.5*mm),"screen faces you",font=ft(23),fill="#111",anchor="mm")
for cx,cy,q in ((76,17,11),(76,17,3.5),(90.5,25,3.6)): d.ellipse((fx+(cx-q)*mm,fy+(cy-q)*mm,fx+(cx+q)*mm,fy+(cy+q)*mm),fill="#ff8200",outline="#7c3a00",width=4)
for i,t in enumerate(("Numbered dots match the wire list on the wiring drawing. The Flipper outline is approximate; the header sets the real position.","Pink rings: enlarge these holes for the zip ties that hold the antenna connectors.")): d.text((40,fy+fh+34+i*36),t,font=ft(24),fill="#111")
im.save(OUT/"layout-top.png")

# ---------- back
im,d,X,Y=board(True,"Wiring: looking at the BACK (solder side)",["The board is turned over left to right, Flipper edge still at the bottom. From this side the letters run right to left.","Crossing wires are insulated and do not join. Only the numbered, 5V and G dots are joints. Grey X: spare leg, leave empty."],860)
def dash(x0,y0,x1,y1,t,ty):
    for a,b,c,e in ((x0,y0,x1,y0),(x1,y0,x1,y1),(x1,y1,x0,y1),(x0,y1,x0,y0)):
        n=int(max(abs(c-a),abs(e-b))/14)
        for i in range(0,n,2): d.line((a+(c-a)*i/n,b+(e-b)*i/n,a+(c-a)*(i+1)/n,b+(e-b)*(i+1)/n),fill="#fde68a",width=3)
    lab(d,(x0+x1)/2,ty,t,25,"#fde68a")
for b,c in (("A",AC),("B",BC)): dash(X(c+9.5),Y(33.5),X(c-.5),Y(8.8),f"{b} (other side)",Y(18))
dash(X(LC+17.8),Y(LTOP+.5),X(LC-1.1),Y(LBOT-.5),"LoRa32 V3 (other side)",Y(21))
def ln(r,c,w=8): q=[(X(a),Y(b)) for a,b in r]; d.line(q,fill="#f5f5f4",width=w+4,joint="curve"); d.line(q,fill=c,width=w,joint="curve")
for r in GR: ln(r,"#111111")
for r in VR: ln(r,RED)
for n,c,t,e,r in W: ln(r,c)
def tag(x,y,s,a="mm"): d.text((x,y),s,font=ft(17,True),fill="white",anchor=a,stroke_width=4,stroke_fill="#14392a")
for c,r in SPARE: x,y=X(c),Y(r); d.ellipse((x-10,y-10,x+10,y+10),fill="#6b7280",outline="white",width=2); d.line((x-6,y-6,x+6,y+6),fill="white",width=3); d.line((x-6,y+6,x+6,y-6),fill="white",width=3)
for k,(c,r,l) in pins.items():
    if k==NOLEG: continue
    pin(d,X(c),Y(r),k); b,h,i=k
    if k not in used or b=="F": continue
    if b=="LoRa": tag(X(c),Y(r)+(26 if h=="J3" else -28),l)
    elif b=="A" and h=="L": tag(X(c)+22,Y(r),l,"lm")          # outside, clear of the wires
    elif b=="B": tag(X(c)-22,Y(r),l,"rm")                     # under B, clear of the wires
    else: tag(X(c)+22,Y(r),l,"lm")
for n in range(1,19): tag(X(P("F","",n)[0]),Y(1)+28,str(n))
top=OY+BH+100; d.text((40,top),"Wires: letter column, then row",font=ft(32,True),fill="#111")
nm=lambda k: "{}, {}".format(cn(P(*k[:3])[0]),P(*k[:3])[1])
items=[(n,c,t,"   to   ".join(nm(k) for k in e)) for n,c,t,e,r in W]
items.append(("5V",RED,"5V: three hops, Flipper pin 1 to all boards",f"Flipper 1:  {nm(V5[0])}    LoRa:  {nm(V5[1])}"))
items.append(("G","#111111","Ground: five hops join all six","Flipper 8, 11, 18:  "+",  ".join(cn(P(*k)[0]) for k in GND[:3])+",  row 1"))
for i,(n,c,t,s) in enumerate(items):
    x=40+(i//5)*760; y=top+62+(i%5)*100
    d.ellipse((x,y,x+42,y+42),fill=c); d.text((x+21,y+21),str(n),font=ft(20 if n!="5V" else 18,True),fill="white",anchor="mm"); d.text((x+58,y-3),t,font=ft(25,True),fill="#111"); d.text((x+58,y+29),s,font=ft(24),fill="#333")
    if n=="5V": d.text((x+58,y+61),f"B:  {nm(V5[2])}    A:  {nm(V5[3])}",font=ft(24),fill="#333")
d.text((x+58,y+61),f"A:  {nm(GND[3])}    B:  {nm(GND[4])}    LoRa:  {nm(GND[5])}",font=ft(24),fill="#333")
x,y=1590,top
for s,b in (("Leave unconnected",1),("Flipper pin 9 (3V3), every 3V3 pin,",0),("ESP32 TX and RX, LoRa Ve, 43 and 44.",0),("",0),("Power: always from the Flipper",1),("Turn on 5V on GPIO in the Flipper menu.",0),("Never plug USB into a seated board.",0),("Lift it out of its socket to flash it.",0),("Take this board off the Flipper before",0),("charging the Flipper.",0),("",0),("Always",1),("Connect the 915 MHz antenna before",0),("powering the LoRa board.",0)):
    d.text((x,y),s,font=ft(27 if b else 24,b),fill="#b91c1c" if b else "#111"); y+=38 if s else 20
im.save(OUT/"layout-solder.png")
if __name__=="__main__":
    for t,c,r in (("A",AC,12),("A",AC+9,33),("B",BC,12),("B",BC+9,33),("LoRa",LC,LBOT),("LoRa",LC+17,LTOP),("F1",15,1),("F8",22,1),("F9",29,1),("F18",38,1)): print(t,cn(c),r)
