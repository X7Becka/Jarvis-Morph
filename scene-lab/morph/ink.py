"""One-bit animation cels for the cube. Geometry in a 176 x 176 stage."""
from PIL import Image,ImageDraw,ImageFilter,ImageChops,ImageOps
from math import sin,cos,pi,sqrt,tau
S=176
def mask(im):
    # Treat colour boundaries as engraved lines. Preserve isolated dark objects.
    im=im.resize((120,120),Image.Resampling.LANCZOS)
    a=im.getchannel('A').point(lambda x:255 if x>116 else 0)
    rgb=im.convert('RGB')
    gray=rgb.convert('L')
    edge=Image.new('L',a.size)
    for c in rgb.split():
        diff=ImageChops.subtract(c.filter(ImageFilter.MaxFilter(3)),c.filter(ImageFilter.MinFilter(3)))
        edge=ImageChops.lighter(edge,diff)
    edge=ImageChops.multiply(edge.point(lambda v:255 if v>82 else 0),a.filter(ImageFilter.MinFilter(5)))
    dark=ImageChops.multiply(gray.point(lambda v:255 if v<87 else 0),a.filter(ImageFilter.MinFilter(3)))
    if dark.histogram()[255]<a.histogram()[255]*.29:edge=ImageChops.lighter(edge,dark)
    return ImageChops.subtract(a,edge)

class Stage:
    def __init__(self,phase):
        self.p=phase
        self.im=Image.new('L',(S,S))
        self.d=ImageDraw.Draw(self.im)
    def oval(self,x,y,w,h=None,c=255):
        if h is None:h=w
        self.d.ellipse((x-w,y-h,x+w,y+h),fill=c)
    def line(self,pts,w=2,c=255):
        self.d.line(pts,fill=c,width=w,joint='curve')
    def poly(self,*pts,c=255):self.d.polygon(pts,fill=c)
    def star(self,x,y,r,c=255):
        self.poly(*[(x+cos(i*pi/4)*r*(.32 if i%2 else 1),y+sin(i*pi/4)*r*(.32 if i%2 else 1)) for i in range(8)],c=c)
    def ring(self,x,y,r,w=2):
        self.d.ellipse((x-r,y-r,x+r,y+r),outline=255,width=w)
    def put(self,im,x=88,y=88,w=120,h=None,rot=0):
        obj=im.resize((round(w),round(h or w)),Image.Resampling.BILINEAR)
        if rot:obj=obj.rotate(rot,Image.Resampling.BILINEAR,expand=True)
        self.im.paste(255,(round(x-obj.width/2),round(y-obj.height/2),round(x-obj.width/2)+obj.width,round(y-obj.height/2)+obj.height),obj)
    def ground(self,y=142,n=4):
        for j in range(n):
            x=8+(139-139*self.p+37*j)%139
            self.line([(x,y+5*(j%2)),(x+10+j*3,y+5*(j%2))],2)
    def spark(self,x,y,n=6,r=28):
        for j in range(n):
            u=(self.p+j*.37)%1;a=j*tau/n
            self.star(x+r*u*cos(a),y+r*u*sin(a),1+5*sin(pi*u))
    def waves(self,y):
        for j in range(2):
            self.line([(x,y+8*j+3*sin(x*.145+self.p*tau+j)) for x in range(10+19*j,166-19*j)],2)
    def spray(self,x,y,r=47,n=7):
        for j in range(n):
            u=(self.p+.38*j)%1
            self.oval(x+(j/(n-1)-.5)*2*r*u,y-r*(.6+.4*(j%2))*4*u*(1-u),2,3)

# One cycle covers 100 stage pixels. In stance, every paw stays fixed
# to a ground mark. The swing returns forward with matching end velocities.
def paw(phase,rear,offset,hare=False):
    u=(phase+offset+(.5 if rear else 0))%1
    base=57 if rear else 114
    if u<.4:return base+20-100*u,133
    q=(u-.4)/.6
    progress=q*q*(3-2*q)
    return (base-20+40*progress-60*q*(1-q)*(1-2*q),
            133-(21+7*hare)*sin(pi*q)**2)

def runner(s,i):
    # Spine flexes while the hind legs push off and the forelegs reach.
    p=s.p*tau;sn=sin(p);cs=cos(p)
    hare=i==9;fox=i==7;cat=i in (10,25,26,27);horse=i in (20,24,32,87);bear=i==8
    hip=63+4*cs;back=89+(9 if hare else 5)*sn-(9 if horse else 0)
    chest=108-4*cs;front=back+5*cs
    def leg(rear,offset):
        x,y=(hip,back) if rear else (chest,front)
        fx,fy=paw(s.p,rear,offset,hare)
        knee=(x+.42*(fx-x)+(13 if rear else -8),y+16-(133-fy)*.38)
        ankle=(fx+(-7 if rear else -3),fy-8)
        s.line([(x,y),knee,ankle,(fx,fy),(fx+6,fy)],5 if horse else 6)
        s.poly((x-10,y),(x+10,y),(knee[0]+4,knee[1]+4),(knee[0]-5,knee[1]+3))
        s.oval(fx+4,fy,4,2)
    for rear in (True,False):leg(rear,.15)
    if bear:s.oval(84,back-2,39,26)
    if hare or bear:s.oval(hip-16,back-6,9)
    else:
        pts=[]
        for j in range(13):
            u=j/12; x=hip-9-u*42
            y=back-7+(16 if horse else 5)*u+(12 if fox else 8)*sin(4*u-p)*u
            if cat:y-=21*u*u
            pts.append((x,y))
        for j,pt in enumerate(pts):
            s.oval(*pt,2 if cat else 3+(10 if fox else 5)*sin(pi*j/13))
        if fox:s.line([(pts[9][0]+2,pts[9][1]-16),(pts[9][0]-3,pts[9][1]+16)],3,0)
    s.oval(hip,back,19,23 if bear else 17)
    s.oval(chest,front,18,22 if bear else 17)
    s.poly((hip,back-17),(87,back-16-5*cs),(chest,front-17),(chest,front+16),(86,back+10),(hip,back+15))
    for rear in (True,False):leg(rear,0)
    x=chest+20;y=front-(29 if horse else 19)-3*sn
    s.poly((chest-12,front-10),(x-7,y-10),(x+10,y+5),(chest+9,front+12))
    s.oval(x,y,16,15)
    if hare:
        for j in (0,1):s.line([(x-6,y-8),(x-26-j*16,y-34+11*j+cs*7)],8)
    elif bear or cat and i!=10:
        for j in (-9,6):s.oval(x+j,y-13,6)
    else:
        for j in (-10,2):
            s.poly((x+j-4,y-8),(x+j-8+sn*3,y-(26 if fox else 23)),(x+j+8,y-9))
    if horse:
        s.poly((x-3,y+7),(x+12,y-11),(x+24,y+12),(x+14,y+16))
        s.poly((x-6,y-12),(chest-20,front-9),(chest-5,front-6))
        if i==87:s.poly((x+4,y-12),(x+23,y-38),(x+11,y-8))
        if i==24:
            s.line([(x-4,y-8),(x-22,y-31),(x-24,y-45)],4)
            s.line([(x-18,y-25),(x-35,y-30),(x-40,y-39)],3)
        if i==32:
            for z in range(6):s.line([(hip+z*8,back-14),(hip+z*8+5,back+6)],3,0)
    elif not hare:
        nose=x+(20 if cat or bear else 29)
        s.poly((x+9,y-6),(nose,y+1),(nose-3,y+8),(x+4,y+12))
        s.oval(nose-1,y+1,2,2,0)
        s.line([(x+12,y+6),(nose-2,y+7)],2,0)
        if i in (6,7,11):
            s.poly((x-12,y-8),(chest-12,front-20),(chest+6,front-15),(chest-7,front-6),(x+9,y+8))
            s.line([(x-9,y+8),(x-2,y+15),(x-7,y+16)],2,0)
        if i==11:
            s.oval(x+19,y+10,3,6)
            s.oval(x-12,y,7,13,0);s.oval(x-12,y,5,11)
        if i==10:
            for z in (-1,1):s.line([(x+9,y+5),(x+27,y+5+z*6)],1)
        if i==26:
            s.oval(x-9,y+3,27,27)
            s.line([(x-8,y-13),(x-12,y),(x-4,y+12),(x+8,y+13)],3,0)
            s.oval(*pts[-1],5)
        if i==25:
            for z in range(5):s.poly((hip+z*10,back-14),(hip+z*10+6,back-14),(hip+z*10+5,back+1),c=0)
        if i==27:
            for z in range(11):s.oval(hip+(z*13)%53,back-10+z%3*7,2,2,0)
    s.oval(x+8,y-3,3,3,0)
    for j in range(7):
        x=6+(25*j-100*s.p)%175
        if x<158:s.line([(x,138),(x+12,138)],2)
    for j in range(3):
        q=(s.p+j/3)%1
        s.oval(48-36*q,132-10*q,1+2*q)

ACCENTS={86:0xfd02,133:0xfdc4,181:0xff28,251:0xf66b,252:0xbfe9,253:0xff46,254:0xff26}
def scene(i,im,p):
    s=Stage(p);a=p*tau;sn=sin(a);cs=cos(a)
    up=sin(p*pi);x=88+sn*8;y=88+cs*5
    if i in (6,7,8,9,10,11,20,24,25,26,27,32,87):
        runner(s,i);label='Скачет' if i in (20,24,32,87,9) else 'Бежит'
    elif i in (12,13,14,15,17,18,19,21,22,23,29,30,31,33,34,35,36,38,39,40,41,42,43,44):
        # Food is tossed up to the muzzle, then breaks into crumbs.
        label='Ловит угощение'
        s.put(im,88,68+7*up**6,106,108-9*up**6,6*sn)
        if p<.58:
            u=p/.58;fx=29+59*u;fy=154-56*u-25*sin(pi*u)
            s.oval(fx,fy,9-4*u,8-3*u);s.line([(fx,fy-6),(fx+6,fy-13)],3)
        else:
            for j in range(6):
                u=(p-.58)/.42
                s.oval(88+(j-2.5)*16*u,102+49*u*u-17*u*(j%3),2)
        s.ground(156)
    elif i==16:
        label='Ловит муху'
        s.put(im,65,101,103)
        fx=134+15*cs;fy=44+12*sin(2*a)
        if .25<p<.75:
            r=min(1,2*sin((p-.25)*tau))
            s.line([(82,113),(82+r*(fx-82),113+r*(fy-113))],4)
        if p<.52 or p>.9:
            s.oval(fx,fy,4);s.ring(fx-4,fy-6,4);s.ring(fx+4,fy-6,4)
    elif i==28:
        label='Пускает фонтан'
        s.put(im,102,105,117,rot=4*sn);s.spray(40,76,34)
    elif i in (37,59,60,61,62,65):
        label='Перепрыгивает кочки'
        s.put(im,88,109-52*up,90,90+9*sn,12*sn)
        s.ground(157)
        for j in range(2):s.oval(15+(140*(1-p)+70*j)%140,149,10,4)
    elif i in (46,47,48,49,50,51,52,53,54,55,63,89,101,102):
        label='Взмахивает крыльями' if i not in (101,102) else 'Парит'
        yy=88-9*cs
        if i in (46,47,48):
            for d in (-1,1):
                tip=yy+45*sn
                s.poly((88,yy),(88+31*d,yy-14),(88+78*d,tip-12),(88+65*d,tip+6),(88+74*d,tip+5),(88+46*d,tip+22),(88+30*d,yy+20))
                for k in range(3):s.line([(88+39*d,yy+k*6),(88+(64-k*5)*d,tip+k*5)],2,0)
        if i in (49,50,51,52,53):
            s.put(im,x,yy,92+39*cs,98,10*sn)
            s.line([(16,157),(21,135)],2);s.star(21,135,10)
        elif i in (54,55,63,89,101,102):
            s.put(im,x,yy,110+10*cs,99,10*sn)
            for d in (-1,1):
                s.poly((88+d*42,yy+5),(88+d*76,yy+49*sn),(88+d*55,yy+10),(88+d*32,yy+16))
        else:
            for d in (-1,1):
                s.poly((88+d*17,yy-6),(88+d*46,yy-2+13*sn),(88+d*52,yy+11+22*sn),(88+d*17,yy+16))
            s.oval(88,yy,21,24,0)
            s.put(im,88,yy,82,83,4*sn)
        for j in range(3):s.line([(11+5*j,121+8*j),(26+5*j+7*sn,121+8*j)],2)
    elif i in (45,56,57,58,64,66,67,68,69,70,71,72,73,74,75,78,79,80,81,212,213,214):
        label='Плывёт по волнам'
        s.put(im,88+22*sn,87+10*sin(2*a),108-8*cs,106+7*cs,13*cs)
        s.waves(143)
        for j in range(4):
            q=(p+.26*j)%1
            s.ring(145+7*sin(tau*q),129-108*q,2+4*q)
    elif i in (76,77):
        label='Выпускает пузырьки'
        s.put(im,x,107,105,rot=6*sn)
        for j in range(8):
            q=(p+.16*j)%1;s.ring(80+28*sin(j*3+4*q),89-81*q,2+5*q)
    elif i in (82,83,84):
        label='Ползёт по траве'
        s.put(im,88-20*sn,107+4*cs,108+14*sn,100-13*sn,6*cs);s.ground(161)
        for j in range(6):
            xx=10+(j*27-162*p)%162
            s.line([(xx,157),(xx-5,145+j%3*3)],2)
    elif i==85:
        label='Спускается на паутине'
        s.line([(88,2),(88,82+35*sn)],2)
        s.put(im,x,88+35*sn,82+10*cs,80,15*sn)
    elif i==86:
        label='Дышит огнём'
        s.put(im,114,94,105,rot=9*sn)
        length=53*up
        s.poly((84,83),(70-length*.5,72),(74-length*.8,76),(71-length,62),(61-length,86),(64-length*.5,98),(82,89),c=170)
        for j in range(5):s.star(14+(j*11-55*p)%55,76+18*sin(a+j),3)
    elif i in (88,93,97,99,114,210,211,215):
        label='Взлетает'
        s.put(im,x,91+24*cs,103,103+7*sn,10*sn)
        for j in range(5):
            q=(p+j*.21)%1;s.star(18+(j%2)*141,15+143*q,5*up+1)
    elif i in (90,91,92,94,95,96,98,103,104,105,106,107,108,109,110,111,112,113,194,195):
        magic=i in (90,91,92,94,95,96,98,111)
        label='Колдует' if magic else 'Машет рукой'
        s.put(im,72,93+4*sn,109,rot=5*sn)
        hx=131+17*sn;hy=68+9*cs
        s.line([(106,126),(135,113),(hx,hy)],8)
        if magic:
            s.line([(hx,hy+12),(hx-8,hy-29)],4);s.star(hx-8,hy-29,9);s.spark(hx-8,hy-29,6,20)
        else:
            s.oval(hx,hy,8,10)
            for k in range(-2,3):s.line([(hx+k*3,hy),(hx+k*6+5*sn,hy-19+abs(k)*3)],3)
    elif i==100:
        label='Сканирует пространство'
        s.put(im,88,88,125)
        z=88+66*sn
        s.line([(13,z),(163,z)],6,0);s.line([(12,z),(164,z)],2)
    elif i==115 or i==206:
        label='Катится'
        s.put(im,88,97-11*abs(sn),104,rot=-360*p);s.ground(151)
    elif i in (116,117,118,120,121,122,128,130):
        label='Роняет листья'
        s.put(im,x,88,112,rot=-9*sn)
        for j in range(5):
            q=(p+j*.19)%1;xx=88+(1 if j%2 else -1)*(44+17*sin(5*q+j))
            yy=48+106*q
            s.poly((xx-5,yy),(xx+4,yy-5),(xx+3,yy+3),(xx,yy+4))
    elif i in (119,123,124,125,126,127,129):
        label='Распускается'
        h=48+85*up
        s.put(im,88,151-h/2,46+81*up,h,4*sn)
        s.ground(152)
        if up>.6:s.spark(88,65,9,73)
    elif i in (131,132,138,143,168,169):
        label='Покрывается снегом'
        s.put(im,88,99,118)
        for j in range(18):
            q=(p+j*.173)%1
            s.star(15+(j*43)%138+6*sin(6*q),9+146*q,2+j%3)
        s.oval(88,154,70,4+10*up)
    elif i in (133,137,174,181):
        label={133:'Извергается',137:'Разбивается на брызги',174:'Бьёт струями',181:'Горит'}[i]
        s.put(im,88,111,109,114+5*sn)
        if i==181:
            s.oval(88+6*sn,53,7,16+6*cs,170)
            s.spark(88,46,5,38)
        else:s.spray(88,72,58,11)
    elif i in (134,135,136,173):
        label='Встречает прибой'
        s.put(im,x,84+6*cs,118,118+7*sn,3*sn);s.waves(140);s.spray(37,130,25,4)
    elif i in (139,146,147,148,150,151,152,153,154,155):
        label='Восходит над горизонтом'
        s.put(im,88-35*cs,133-76*up,98,rot=15*sn)
        s.d.rectangle((0,132,175,175),fill=0)
        s.waves(139)
        for j in range(4):s.star(17+45*j,18+8*sin(a+j),3+2*cos(a+j))
    elif i in (140,141,142,149,156,157,158,159,160,161,162,163,164,165):
        label='Рассыпает искры'
        s.put(im,x,y,100+10*sn,112,12*sn)
        s.spark(88,88,16,84)
        for j in range(4):s.star(88+71*cos(a+j*pi/2),88+71*sin(a+j*pi/2),4+2*cs)
    elif i in (144,145):
        label='Покачивается на ветру'
        s.put(im,x,y,119,rot=13*sn)
        s.line([(0,23),(42,49),(x,58)],3)
        s.oval(25+14*sn,32,9,4)
    elif i in (166,167,170,171,172,176,177):
        label='Открывает створки'
        s.put(im,88,84,135)
        s.d.rectangle((66,98,110,151),fill=0,outline=255,width=3)
        for d in (-1,1):
            xx=88+20*d
            s.poly((xx,101),(xx-d*18*(1-up),101+12*up),(xx-d*18*(1-up),147-7*up),(xx,147))
        if up>.4:s.star(88,125,8*up)
    elif i in (175,190,191,192,193):
        label={175:'Вращается',190:'Переворачивается',191:'Отсчитывает время',192:'Ищет север',193:'Звонит'}[i]
        if i==191:
            s.ring(88,88,59,6)
            for j in range(12):s.oval(88+47*sin(j*pi/6),88-47*cos(j*pi/6),3)
            s.line([(110,72),(88,88),(88+40*sn,88-40*cs)],5);s.oval(88,88,6)
        else:
            s.put(im,88,88,109,rot=360*p if i in (175,190) else 32*sn)
            if i==193:
                for d in (-1,1):s.line([(88+d*62,86),(88+d*(71+6*cs),80)],3)
    elif i in (178,179,180,182,183,184,185,186,187,188,189):
        label={178:'По ней взбираются',179:'Убаюкивает',180:'Качается',182:'Светит',183:'Подметает',184:'Собирает яблоки',185:'Набирает воду',186:'Выпускает конфетти',187:'Перелистывает страницу',188:'Разворачивается',189:'Показывает путь'}[i]
        s.put(im,x,96,108+14*sn if i==188 else 108,rot=(22 if i in (180,183) else 4)*sn)
        if i==178:
            z=136-91*p;s.oval(x-24,z,7);s.line([(x-24,z+6),(x-28,z+18)],5)
        elif i==179:
            for j in range(3):
                xx=96+19*j;yy=56-16*j+6*sn;s.line([(xx,yy),(xx+11,yy),(xx,yy+10),(xx+11,yy+10)],2)
        elif i in (180,183):s.ground(154)
        elif i in (184,185):
            for j in range(3):
                q=(p+j/3)%1;s.oval(49+34*j,10+85*q,6,7)
        elif i==187:s.poly((88,63),(86+47*cs,42),(86+47*cs,121),(88,136))
        elif i==189:
            for j in range(int(p*12)):s.oval(35+j*9,89+20*sin(j),3,3,0)
        else:s.spark(88,65,12,60)
    elif 196<=i<=205:
        label='Едет по дороге'
        s.put(im,x,95+2*sin(3*a),117);s.ground(153)
        for j in range(3):
            q=(p+j/3)%1;s.ring(117+42*q,65-41*q,2+6*q)
    elif i in (207,208,209):
        label='Набирает высоту'
        s.put(im,69+37*p,108-50*p,112,rot=5*sn)
        for j in range(3):
            z=22+j*11+8*sn;s.line([(z,151),(z+18,133)],3)
    elif 216<=i<=240:
        label='Исчезает по кусочку'
        s.put(im,88,88,115,rot=6*sn)
        for j in range(int(6*p)):
            s.oval(132-j*12,52+j*15,23,23,0)
            for k in range(3):s.oval(125+10*k,57+j*18+40*((p*4+k*.34)%1),2)
    elif i in (241,242,243,244,245,246,247,248,249,250):
        label={241:'Подмигивает',242:'Хохочет',243:'Плачет',244:'Дрожит от испуга',245:'Выпускает пар',246:'Видит сон',247:'Посылает сердечки',248:'Играет мелодию',249:'Танцует',250:'Задувают свечи'}[i]
        s.put(im,88+(6*sin(a*4) if i==244 else 3*sn),y,111,110+10*sin(2*a),18*sn if i==249 else 4*sn)
        if i==241 and cs<0:
            s.oval(108,80,14,9);s.line([(99,82),(117,82)],3,0)
        elif i in (243,245):
            for j in range(6):
                q=(p+.4*j)%1;s.ring(88+(-1)**j*(39+24*q),80+(77 if i==243 else -64)*q,3+3*q)
        elif i==247:
            for j in range(3):
                xx=28+j*59;yy=65-50*((p+j*.33)%1)
                s.oval(xx-4,yy,5);s.oval(xx+4,yy,5);s.poly((xx-9,yy),(xx+9,yy),(xx,yy+12))
        elif i==246:
            s.line([(126,34+9*sn),(147,34+9*sn),(126,55+9*sn),(147,55+9*sn)],4)
        elif i==250:
            for j in range(3):s.oval(60+28*j,42,3,8*max(0,cs))
            s.spark(88,42,9,38)
        else:s.spark(88,88,13,85)
    elif i==251:
        label='Несёт остров на панцире'
        # The island shares the curve of the moving shell.
        x=83+6*sn;y=107+4*cs
        for d in (-1,1):
            s.line([(x+d*32,y+4),(x+d*(39+6*sn),y+17+6*d*cs)],9)
        s.oval(x,y,54,18);s.oval(x,y-8,49,26)
        s.oval(x+63,y-7,16,13);s.oval(x+68,y-11,3,3,0)
        s.line([(x+66,y-2),(x+78,y-4)],2,0)
        s.poly((x-47,y-3),(x-68,y-8),(x-46,y+7))
        s.line([(x+j,y+6-j*j/240) for j in range(-48,49)],3,0)
        for j in (-26,0,26):
            s.line([(x+j-9,y-23),(x+j,y-11),(x+j-5,y+1)],2,0)
        s.oval(x,y-34,33,6,170)
        for d in (-1,1):
            tx=x+17*d+4*sn;ty=y-68-10*d
            s.line([(x+8*d,y-34),(x+9*d,y-55),(tx,ty)],5)
            for k in (-1,1):
                for h in (0,1):
                    s.poly((tx,ty),(tx+k*13,ty-10+14*h),(tx+k*24,ty-4+19*h),(tx+k*11,ty-4+14*h))
        s.waves(146)
    elif i==252:
        label='Шелестит листьями'
        for j in range(10):
            u=j/9
            x=24+120*u;y=143-105*u-19*sin(pi*u)+7*sn*u
            if j:s.line([prev,(x,y)],7-j//2)
            prev=(x,y)
            if j in (0,4,8):continue
            angle=(-1.95 if j%2 else .65)+.24*sin(a+j)
            length=40-11*u
            dx,dy=length*cos(angle),length*sin(angle)
            s.poly((x,y),(x+.25*dx-.2*dy,y+.25*dy+.2*dx),(x+.59*dx-.23*dy,y+.59*dy+.23*dx),(x+dx,y+dy),(x+.58*dx+.23*dy,y+.58*dy-.23*dx),(x+.22*dx+.2*dy,y+.22*dy-.2*dx))
            s.line([(x+.1*dx,y+.1*dy),(x+.66*dx,y+.66*dy)],2,170)
    elif i==253:
        label='Оставляет огненный след'
        for j in range(-2,3):
            s.line([(91-k,90+j*5+k*.55+(j*4+9)*sin(k*.06+a)) for k in range(73)],4)
        s.oval(95,y,30,13);s.oval(121,y-12,11)
        s.poly((129,y-15),(146,y-10),(128,y-6));s.oval(124,y-15,2,2,0)
        for j in range(6):
            s.poly((73,y),(109,y),(40+9*j,60+j*4+37*sn))
        s.spark(45,99,9,38)
    elif i==254:
        label='Едет по дороге'
        y=82+2*sn
        s.oval(88,y,58,40)
        s.oval(88,y-40,35,5);s.star(88,y-50,10,170)
        for d in (-1,1):
            s.oval(88+d*24,y-6,16,19,0)
            s.line([(88+d*24,y-25),(88+d*24,y+12)],2)
            x=88+d*40
            s.oval(x,123,24,24,0);s.ring(x,123,21,4)
            for j in range(8):s.line([(x,123),(x+19*cos(a+j*pi/4),123+19*sin(a+j*pi/4))],2)
        s.ground(150)
    else:raise ValueError(i)
    if i in (116,117):
        s.poly((x-5,102),(x+6,102),(90,146),(104,153),(67,153),(83,146))
        s.line([(x,115),(x-20,91)],5)
        s.line([(x,119),(x+18,100)],5)
    elif i in (103,104,105):
        s.poly((49,57),(44,29),(60,42),(73,20),(86,42),(102,29),(96,57))
        for q in (57,73,89):s.oval(q,50,3,3,0)
    elif i==34:
        s.oval(87,87,27,21,0)
        s.oval(87,87,24,17)
        for q in (-1,1):
            s.oval(87+q*7,82,3,4,0)
            s.oval(87+q*16,66,5,4,0)
        s.line([(74,94),(100,94)],2,0)
    elif i==132:
        s.poly((40,114),(87,42),(133,116))
        s.line([(61,84),(77,76),(88,89),(101,75),(117,90)],4,0)
    elif i==131:
        s.line([(60,91),(85,70),(109,87),(126,87)],3,0)
        s.line([(85,70),(91,96),(76,125)],3,0)
    elif i==160:
        s.line([(51,77),(123,77)],3,0)
        s.line([(73,59),(83,77),(93,59),(102,77),(90,117)],3,0)
    if i==133:
        s.line([(88,64),(84,78),(92,83),(86,97),(93,108)],4,170)
        for j in range(5):s.oval(88+(j-2)*12,40+11*sin(a+j),3,3,170)
    if i==253:
        s.line([(91-k,90+k*.55+9*sin(k*.06+a)) for k in range(73)],3,170)
    main=s.im.point(lambda x:255 if x>=128 else 0,'1')
    accent=s.im.point(lambda x:255 if x==170 else 0,'1') if i in ACCENTS else None
    return main,label,accent
