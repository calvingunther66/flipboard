"""Draws layout-top.png (front) and layout-solder.png (back, mirrored).

Pins, wires and routes live in one table; the asserts below fail if a wire
does not touch the pins it names. Internally row 1 is the Flipper edge and
row 54 the top; the drawings print the letters that are on the board.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
OUT=Path(__file__).resolve().parent
F="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"; FB=F.replace("Sans.","Sans-Bold.")
ft=lambda n,b=False: ImageFont.truetype(FB if b else F,int(n))
COLS,ROWS=33,54
L=["3V3","3V3","RST","4","5","6","7","15","16","17","18","8","3","46","9","10","11","12","13","14","5V","GND"]
R=["GND","TX","RX","1","2","42","41","40","39","38","37","36","35","0","45","48","47","21","20","19","GND","GND"]
J3=["GND","3V3","3V3","37","46","45","42","41","40","39","38","1","2","3","4","5","6","7"]
J2=["GND","5V","Ve","Ve","44","43","RST","0","36","35","34","33","47","48","26","21","20","19"]
FL=["5V","PA7","PA6","PA4","PB3","PB2","PC3","GND","3V3","SWC","GND","SIO","TX","RX","PC1","PC0","PB14","GND"]
pins={}
for b,c in (("A",3),("B",22)):
    for i in range(22):
        pins[b,"L",i+1]=(c,35-i,L[i]); pins[b,"R",i+1]=(c+9,35-i,R[i])
for i in range(18):
    pins["LoRa","J2",i+1]=(8+i,42,J2[i]); pins["LoRa","J3",i+1]=(8+i,51,J3[i])
for n in range(1,19): pins["F","",n]=((4+n) if n<=8 else (10+n),1,FL[n-1])
pins["JP","",1]=(17,10,"5V"); pins["JP","",2]=(18,10,"5V")   # removable power jumper JP1
P=lambda b,h,n: pins[b,h,n][:2]
W=[ # number, colour, text, endpoints (key,label), route
(1,"#dc2626","Flipper pin 1 (5V), JP1-1, LoRa 5V",[("F","",1,"5V"),("JP","",1,"5V"),("LoRa","J2",2,"5V")],[(5,1),(5,2),(17,2),(17,10),(17,40.5),(9,40.5),(9,42)]),
(2,"#ea580c","A 5V, JP1-2, B 5V",[("A","L",21,"5V"),("JP","",2,"5V"),("B","L",21,"5V")],[(3,15),(2.2,15),(2.2,11.5),(18,11.5),(18,10),(20.5,10),(20.5,15),(22,15)]),
(3,"#d97706","Flipper pin 13 (TX) to A GPIO16",[("F","",13,"TX"),("A","L",9,"16")],[(23,1),(23,5),(14,5),(14,27.5),(3.5,27.5),(3,27)]),
(4,"#2563eb","A GPIO15 to Flipper pin 14 (RX)",[("A","L",8,"15"),("F","",14,"RX")],[(3,28),(3.5,28.5),(15,28.5),(15,6.5),(24,6.5),(24,1)]),
(5,"#7c3aed","A GPIO1 to B GPIO18",[("A","R",4,"1"),("B","L",11,"18")],[(12,32),(19.5,32),(19.5,25),(22,25)]),
(6,"#0f9f92","B GPIO17 to A GPIO2",[("B","L",10,"17"),("A","R",5,"2")],[(22,26),(18.5,26),(18.5,31),(12,31)]),
(7,"#db2777","A GPIO6 to LoRa GPIO5",[("A","L",6,"6"),("LoRa","J3",16,"5")],[(3,30),(3.5,30.5),(5.5,30.5),(5.5,38),(22.5,38),(22.5,50.5),(23,51)]),
(8,"#0ea5e9","LoRa GPIO4 to A GPIO7",[("LoRa","J3",15,"4"),("A","L",7,"7")],[(22,51),(21.5,50.5),(21.5,37),(7,37),(7,29.5),(3.5,29.5),(3,29)]),
(9,"#a16207","B GPIO6 to LoRa GPIO7",[("B","L",6,"6"),("LoRa","J3",18,"7")],[(22,30),(22.5,30.5),(24.5,30.5),(24.5,50.5),(25,51)]),
(10,"#65a30d","LoRa GPIO6 to B GPIO7",[("LoRa","J3",17,"6"),("B","L",7,"7")],[(24,51),(23.5,50.5),(23.5,29.5),(22.5,29.5),(22,29)]),
]
GND=[("F","",8,"GND"),("F","",11,"GND"),("F","",18,"GND"),("A","L",22,"GND"),("B","R",21,"GND"),("LoRa","J2",1,"GND")]
GR=[[(12,1),(12,3)],[(21,1),(21,3)],[(28,1),(28,3)],[(1.4,3),(32.6,3)],[(1.4,3),(1.4,39.5),(8,39.5),(8,42)],[(1.4,14),(3,14)],[(32.6,3),(32.6,15),(31,15)]]
# --- checks: each route starts and ends on the named pins; labels match
for n,c,t,e,r in W:
    assert P(*e[0][:3])==r[0] and P(*e[-1][:3])==r[-1],n
    for k in e: assert P(*k[:3]) in r and pins[k[:3]][2]==k[3],(n,k)
for k in GND:
    assert pins[k[:3]][2]=="GND"; assert any(P(*k[:3]) in r for r in GR),k
sp=[(c,r) for c,r,_ in pins.values()]; assert len(sp)==len(set(sp)) and all(1<=c<=33 and 1<=r<=54 for c,r in sp)
used={k[:3]:(c,n) for n,c,t,e,r in W for k in e}; used.update({k[:3]:("#111111","G") for k in GND})

ORD=("1st","2nd","3rd"); BAND=("#1d4ed8","#b45309","#7e22ce")
def rl(r): t=54-r; return chr(65+t%26),t//26
def rn(r): a,b=rl(r); return f"{ORD[b]} {a}"
S=36; MX,MY=4.36/2.54,7.7/2.54   # px per hole; margins in holes
def board(mirror,title,sub):
    w=int(S*(32+2*MX))+260; hh=int(S*(53+2*MY)); im=Image.new("RGB",(w,hh+(330 if mirror else 992)),"#fbfaf7"); d=ImageDraw.Draw(im)
    ox,oy=130,200
    X=lambda c: ox+S*(MX+((33-c) if mirror else (c-1))); Y=lambda r: oy+S*(MY+54-r)
    d.text((40,24),title,font=ft(38,True),fill="#111")
    for i,s in enumerate(sub): d.text((40,78+i*32),s,font=ft(23),fill="#333")
    d.rounded_rectangle((ox,oy,ox+S*(32+2*MX),oy+hh),12,fill="#1f6b43",outline="#0f3d25",width=3)
    for yy in (oy+22,oy+hh-22-58):
        for i in range(30):
            x=X(2.5+i); d.rounded_rectangle((x-9,yy,x+9,yy+58),8,fill="#cfd8d3")
    for x in (X(1),X(33)):
        for y in (oy+48,oy+hh-48): d.ellipse((x-19,y-19,x+19,y+19),fill="#fbfaf7")
    for c in range(1,34):
        for r in range(1,55): x,y=X(c),Y(r); d.ellipse((x-8,y-8,x+8,y+8),fill="#d9c79a"); d.ellipse((x-4,y-4,x+4,y+4),fill="#173f2a")
    for c in range(1,34):
        b=c%5==0 or c==1
        d.text((X(c),oy-16),str(c),font=ft(19 if b else 15,b),fill="#111",anchor="mm")
        if mirror: d.text((X(c),oy+hh+16),str(c),font=ft(19 if b else 15,b),fill="#111",anchor="mm")
    for r in range(1,55):
        a,b=rl(r)
        for x in (ox-22,ox+S*(32+2*MX)+22): d.text((x,Y(r)),a,font=ft(21,True),fill=BAND[b],anchor="mm")
    for b,(hi,lo) in enumerate(((54,29),(28,3),(2,1))):
        for sd,x in ((-1,ox-44),(1,ox+S*(32+2*MX)+44)):
            d.line((x,Y(hi)-14,x,Y(lo)+14),fill=BAND[b],width=5)
            t=Image.new("RGBA",(260,34),(0,0,0,0)); ImageDraw.Draw(t).text((130,17),f"{ORD[b]} A to Z" if b<2 else "3rd",font=ft(23,True),fill=BAND[b],anchor="mm"); t=t.rotate(90,expand=True)
            im.paste(t,(int(x+sd*24-17),int((Y(hi)+Y(lo))/2-130)),t)
    return im,d,X,Y,ox,oy,hh
def pin(d,x,y,key,small=False):
    if key in used:
        c,n=used[key]; d.ellipse((x-15,y-15,x+15,y+15),fill=c,outline="white",width=3); d.text((x,y),str(n),font=ft(16,True),fill="white",anchor="mm")
    else: d.ellipse((x-8,y-8,x+8,y+8),fill="#e5e7eb",outline="#111")

# ---------- 1. placement, component side
im,d,X,Y,ox,oy,hh=board(False,"Placement: assembled, seen from the front",["Flipper screen facing you. Row letters are the ones printed on the board. Count columns from the left.","Both ESP32s: USB-C DOWN, antenna socket UP. LoRa: USB-C LEFT. Numbered dots match the wire list."])
q=1/2.54
def esp(b,c0):
    x0,x1=X(c0)-S*.5,X(c0+9)+S*.5; y0,y1=Y(35)-S*1.2*q,Y(14)+S*8.2*q
    d.rounded_rectangle((x0,y0,x1,y1),10,fill="#141416",outline="#fde68a",width=4)
    d.rectangle((X(c0+1.5),y0+6,X(c0+7.5),y0+S*6.6),fill="#b8bdc4"); d.rectangle((X(c0+5.9),y0+6,X(c0+7.5),y0+S*1.7),fill="#141416")
    ux,uy=X(c0+6.8),y0+S*.95; d.ellipse((ux-13,uy-13,ux+13,uy+13),fill="#e0a81c",outline="#111",width=2); d.text((ux-26,uy+44),"antenna",font=ft(16,True),fill="#111",anchor="mm")
    for a in (1.9,6.4): d.rounded_rectangle((X(c0+a-1.45)+S*.35,Y(14)+S*1.9,X(c0+a+1.45)+S*.1,Y(14)+S*10*q),6,fill="#d1d5db",outline="#6b7280")
    d.text((X(c0+4.5),Y(23)),"ESP32-S3",font=ft(30,True),fill="white",anchor="mm"); d.text((X(c0+4.5),Y(21)),b,font=ft(64,True),fill="#fde68a",anchor="mm")
    d.text((X(c0+4.5),Y(18.4)),f"columns {c0} and {c0+9}",font=ft(20,True),fill="white",anchor="mm"); d.text((X(c0+4.5),Y(17.4)),"1st T to 2nd O",font=ft(20,True),fill="white",anchor="mm")
    d.text((X(c0+4.5),Y(13.2)),"USB-C down",font=ft(17,True),fill="white",anchor="mm")
    for h,c,s in (("L",c0,1),("R",c0+9,-1)):
        for i in range(1,23):
            x,y=X(c),Y(36-i); k=(b,h,i); pin(d,x,y,k)
            d.text((x+s*22,y),pins[k][2],font=ft(16 if k in used else 13,k in used),fill="#fde68a" if k in used else "#c7cbd1",anchor="lm" if s>0 else "rm")
esp("A",3); esp("B",22)
x0,x1=X(8)-S*2.7*q,X(25)+S*2.0*q; y0,y1=Y(51)-S*1.32*q,Y(42)+S*1.32*q
d.polygon([(x1,Y(48.6)),(x1+S*.9,Y(47.7)),(x1+S*.9,Y(44.8)),(x1,Y(44)),],fill="#f4f4f5",outline="#fde68a")
d.rounded_rectangle((x0,y0,x1,y1),10,fill="#f4f4f5",outline="#b45309",width=4)
d.rounded_rectangle((x0-10,Y(48.2),x0+S*2.8,Y(44.8)),6,fill="#9ca3af",outline="#374151"); d.text((x0+S*1.3,Y(46.5)),"USB-C",font=ft(17,True),fill="#111",anchor="mm")
d.rectangle((X(12.7),Y(49.9),X(25.3),Y(43.2)),fill="#0b1220"); d.text((X(19),Y(47.6)),"LoRa32 V3 screen",font=ft(26,True),fill="#93c5fd",anchor="mm"); d.text((X(19),Y(46.3)),"rows 1st D and 1st M",font=ft(21,True),fill="white",anchor="mm"); d.text((X(19),Y(45.3)),"columns 8 to 25",font=ft(21,True),fill="white",anchor="mm")
ux,uy=x1+S*.45,Y(46.25); d.ellipse((ux-11,uy-11,ux+11,uy+11),fill="#e0a81c",outline="#111",width=2)
for i in range(1,19):
    for h,r,dy in (("J3",51,24),("J2",42,-24)):
        k=("LoRa",h,i); x,y=X(7+i),Y(r); pin(d,x,y,k); d.text((x,y+dy),pins[k][2],font=ft(15 if k in used else 11,k in used),fill="#b45309" if k in used else "#555",anchor="mm")
for a,b_ in ((1,8),(9,18)):
    d.rounded_rectangle((X(P("F","",a)[0])-S*.5,Y(1)-S*.5,X(P("F","",b_)[0])+S*.5,Y(1)+S*.5),5,fill="#0b0f19",outline="#fde68a",width=3)
for n in range(1,19):
    c,r=P("F","",n); pin(d,X(c),Y(r),("F","",n)); d.text((X(c),Y(1)-S*.5-15),str(n),font=ft(16,True),fill="#fff",anchor="mm",stroke_width=4,stroke_fill="#1f6b43")
    k=("F","",n); d.text((X(c),Y(1)-S*.5-36),FL[n-1],font=ft(13,k in used),fill="#fde68a" if k in used else "#cde8d8",anchor="mm",stroke_width=4,stroke_fill="#1f6b43")
d.text((X(16.5),Y(4.4)),"Flipper header, bottom row (3rd B): pin 1 left, pin 18 right",font=ft(21,True),fill="white",anchor="mm",stroke_width=5,stroke_fill="#1f6b43")
d.rounded_rectangle((X(17)-S*.55,Y(10)-S*.55,X(18)+S*.55,Y(10)+S*.55),6,fill="#0b0f19",outline="#fde68a",width=3)
for n in (1,2): pin(d,X(16+n),Y(10),("JP","",n))
for i,t in enumerate(("JP1 power jumper","columns 17 and 18, 2nd S")): d.text((X(17.5),Y(11.9)+i*26),t,font=ft(20 if i==0 else 16,True),fill="#fde68a" if i==0 else "white",anchor="mm",stroke_width=5,stroke_fill="#1f6b43")
for i,t in enumerate(("ON: Flipper powers all","OFF: USB-C powers A and B")): d.text((X(17.5),Y(8.6)+i*26),t,font=ft(17,True),fill="white",anchor="mm",stroke_width=5,stroke_fill="#1f6b43")
for c in (15,19):
    for rr in (54,52): d.ellipse((X(c)-14,Y(rr)-14,X(c)+14,Y(rr)+14),outline="#f472b6",width=4)
d.text((X(17),Y(53)),"915 MHz mount",font=ft(15,True),fill="#fbcfe8",anchor="mm",stroke_width=4,stroke_fill="#1f6b43")
mm=S/2.54; fx=X(5)-21*mm; fy=oy+hh+4; fw,fh=100*mm,40*mm
d.polygon([(fx,fy+fh*.55),(fx+13*mm,fy),(fx+88*mm,fy),(fx+fw,fy+12*mm),(fx+fw,fy+fh-10),(fx+fw-10,fy+fh),(fx+9*mm,fy+fh)],fill="#f1f1f1",outline="#6b7280",width=4)
d.rounded_rectangle((fx+23*mm,fy+5*mm,fx+61*mm,fy+28*mm),18,fill="#ff8c29",outline="#374151",width=4); d.text((fx+42*mm,fy+14*mm),"Flipper Zero",font=ft(34,True),fill="#111",anchor="mm"); d.text((fx+42*mm,fy+18.5*mm),"screen faces you",font=ft(23),fill="#111",anchor="mm")
cx,cy=fx+75*mm,fy+16*mm; d.ellipse((cx-11*mm,cy-11*mm,cx+11*mm,cy+11*mm),fill="#ff8200",outline="#7c3a00",width=4); d.ellipse((cx-3.5*mm,cy-3.5*mm,cx+3.5*mm,cy+3.5*mm),outline="#7c3a00",width=4)
cx,cy=fx+89.5*mm,fy+24*mm; d.ellipse((cx-3.6*mm,cy-3.6*mm,cx+3.6*mm,cy+3.6*mm),fill="#ff8200",outline="#7c3a00",width=4)
yy=fy+fh+26
for t in ("The board lies flat, in line with the Flipper. The boards face the same way as the screen.","The white bars at the edge are solid pads, not holes. The lowest holes (3rd B) are about 7.7 mm up.","Pink rings: enlarge these four holes for the zip ties that hold the 915 MHz antenna connector.","Test-fit the header before soldering. Flipper outline is approximate; the header sets the real position."):
    d.text((40,yy),t,font=ft(21),fill="#b91c1c" if "Test" in t else "#111"); yy+=32
im.save(OUT/"layout-top.png")

# ---------- 2. wiring, seen from the back
im,d,X,Y,ox,oy,hh=board(True,"Wiring: looking at the BACK (solder side)",["The board is flipped left to right, Flipper edge still at the bottom, so column 1 is now on the RIGHT.","Crossing wires are insulated and do not join. Coloured, G and small black dots are joints."])
def dash(x0,y0,x1,y1,t,ty):
    for a,b,c,e in ((x0,y0,x1,y0),(x1,y0,x1,y1),(x1,y1,x0,y1),(x0,y1,x0,y0)):
        n=int(max(abs(c-a),abs(e-b))/14)
        for i in range(0,n,2): d.line((a+(c-a)*i/n,b+(e-b)*i/n,a+(c-a)*(i+1)/n,b+(e-b)*(i+1)/n),fill="#fde68a",width=3)
    d.text(((x0+x1)/2,ty),t,font=ft(25,True),fill="#fde68a",anchor="mm",stroke_width=5,stroke_fill="#1f6b43")
d.text((X(21),Y(8.7)),"JP1 jumper",font=ft(18,True),fill="#fde68a",anchor="mm",stroke_width=5,stroke_fill="#1f6b43")
dash(X(12.5),Y(35.5),X(2.5),Y(10.8),"A (other side)",Y(22)); dash(X(31.5),Y(35.5),X(21.5),Y(10.8),"B (other side)",Y(20)); dash(X(26.6),Y(51.5),X(6.9),Y(41.5),"LoRa32 V3 (other side)",Y(45.5))
def ln(r,c,w=8): d.line([(X(a),Y(b)) for a,b in r],fill="#f5f5f4",width=w+4,joint="curve"); d.line([(X(a),Y(b)) for a,b in r],fill=c,width=w,joint="curve")
for r in GR: ln(r,"#111111")
for n,c,t,e,r in W: ln(r,c)
for c in (12,21,28): x,y=X(c),Y(3); d.ellipse((x-9,y-9,x+9,y+9),fill="#111")
for y_,x_ in ((14,1.4),): d.ellipse((X(x_)-9,Y(y_)-9,X(x_)+9,Y(y_)+9),fill="#111")
def tag(x,y,s,c,a): d.text((x,y),s,font=ft(17,True),fill="white",anchor=a,stroke_width=4,stroke_fill="#14392a")
for k,(c,r,l) in pins.items():
    pin(d,X(c),Y(r),k)
    if k not in used: continue
    b,h,i=k
    if b=="JP": continue
    if b in "AB":
        tag(X(c)+((22 if h=="L" else -22) if l!="GND" and l!="5V" else (-22 if h=="L" else 22)),Y(r),l,None,("lm" if h=="L" else "rm") if l!="GND" and l!="5V" else ("rm" if h=="L" else "lm"))
    elif b=="LoRa": tag(X(c),Y(r)+(-28 if h=="J3" else 28)*(1 if h=="J3" else -1)*1,l,None,"mm")
for n in range(1,19): d.text((X(P("F","",n)[0]),Y(1)+27),str(n),font=ft(16,True),fill="white",anchor="mm",stroke_width=3,stroke_fill="#14392a")
im2=Image.new("RGB",(im.width+900,im.height),"#fbfaf7"); im2.paste(im,(0,0)); d=ImageDraw.Draw(im2)
x=im.width+10; y=200; d.text((x,y),"Wires, as column + row letter",font=ft(30,True),fill="#111"); y+=56
def nm(k): c,r=P(*k[:3]); return f"{c}, {rn(r)}"
def item(n,c,t,s):
    global y
    d.ellipse((x,y,x+40,y+40),fill=c); d.text((x+20,y+20),str(n),font=ft(19,True),fill="white",anchor="mm"); d.text((x+56,y-2),t,font=ft(24,True),fill="#111"); d.text((x+56,y+28),s,font=ft(22),fill="#333"); y+=80
for n,c,t,e,r in W: item(n,c,t,"  to  ".join(("column " if i==0 else "")+nm(k) for i,k in enumerate(e)))
item("G","#111111","Ground: join all six","Flipper 8, 11, 18: columns 12, 21, 28, 3rd B"); y-=16
d.text((x+56,y),f"A: {nm(GND[3])}   B: {nm(GND[4])}   LoRa: {nm(GND[5])}",font=ft(22),fill="#333"); y+=70
for s,b in (("Leave unconnected",True),("Flipper pin 9 (3V3), every 3V3 pin,",False),("ESP32 TX and RX, LoRa Ve, 43 and 44.",False),("",False),
    ("Jumper ON: Flipper powers all three",True),("Turn on 5V on GPIO in the Flipper menu.",False),("No USB cable in A, B or the LoRa board.",False),("",False),
    ("Jumper OFF: USB-C into A",True),("A and B run from the cable. The LoRa",False),("board still runs from Flipper pin 1.",False),("",False),
    ("Always",True),("Lift a board out of its socket to flash it.",False),("Connect the 915 MHz antenna before",False),("powering the LoRa board.",False)):
    d.text((x,y),s,font=ft(26 if b else 22,b),fill="#b91c1c" if b else "#111"); y+=36
im2.save(OUT/"layout-solder.png")

assert rn(10)=="2nd S" and (rn(54),rn(29),rn(28),rn(3),rn(2),rn(1))==("1st A","1st Z","2nd A","2nd Z","3rd A","3rd B")
