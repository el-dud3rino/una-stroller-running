# Draws Resources/icon_60x60.png and icon_30x30.png (stroller, UNA teal). Usage: python Tools/make-icon.py Resources
import sys
from PIL import Image, ImageDraw
T=(0,128,128,255)
def draw(size, S=16):
    u=size*S/60.0                      # design in a 60-unit box
    im=Image.new("RGBA",(size*S,size*S),(0,0,0,0)); d=ImageDraw.Draw(im)
    P=lambda x,y:(x*u,y*u)
    def line(a,b,w): d.line([P(*a),P(*b)],fill=T,width=round(w*u)); [d.ellipse([(p[0]-w/2)*u,(p[1]-w/2)*u,(p[0]+w/2)*u,(p[1]+w/2)*u],fill=T) for p in (a,b)]
    def ring(c,r,w): d.ellipse([(c[0]-r)*u,(c[1]-r)*u,(c[0]+r)*u,(c[1]+r)*u],outline=T,width=round(w*u))
    def disc(c,r): d.ellipse([(c[0]-r)*u,(c[1]-r)*u,(c[0]+r)*u,(c[1]+r)*u],fill=T)
    cx,cy,r=32,25,15
    box=[(cx-r)*u,(cy-r)*u,(cx+r)*u,(cy+r)*u]
    d.pieslice(box,180,270,fill=T)                       # hood
    g=2.2; box2=[(cx-r)*u,(cy-r+g)*u,(cx+r)*u,(cy+r+g)*u]
    d.pieslice(box2,0,180,fill=T)                        # seat
    line((cx-r+1,cy+g+1),(6,9),3.6)                       # handlebar
    line((4,9),(10,9),3.6)                                # grip
    line((cx+r-2,cy+g+3),(52,47),3.2)                     # front fork
    ring((24,47),9,3.2)                # big rear wheel
    ring((52,50),6,3.0)                # front wheel
    return im.resize((size,size),Image.LANCZOS)
if __name__=="__main__":
    out=sys.argv[1]
    for s in (60,30): draw(s).save(f"{out}/icon_{s}x{s}.png")
    big=Image.new("RGBA",(60*8+30*8+60,60*8),(0,0,0,255))
    for i,(s,x) in enumerate(((60,0),(30,60*8+60))):
        a=Image.open(f"{out}/icon_{s}x{s}.png").resize((s*8,s*8),Image.NEAREST); big.alpha_composite(a,(x,0))
    lt=Image.new("RGBA",big.size,(255,255,255,255)); lt.alpha_composite(Image.open(f"{out}/icon_60x60.png").resize((480,480),Image.NEAREST),(0,0))
    sheet=Image.new("RGB",(big.width,960)); sheet.paste(big.convert("RGB"),(0,0)); sheet.paste(lt.convert("RGB"),(0,480)); sheet.save(f"{out}/icon-preview.png")
