"""Rasterize game lettering. Reads the locally installed typefaces, no font file is shipped."""
import pathlib,struct,string,math
from PIL import ImageFont,Image,ImageDraw
src=''.join(f.read_text(encoding='utf8') for f in pathlib.Path('Source/South').iterdir() if f.suffix in ('.inl','.cpp'))
chars=sorted(set(src+string.printable+'阳光阴天阵雨自动手动离合驾驶时速特斯拉宝马公里地平线校园中山大学广州流光联赛竞速南区西北东园测试')-set('\t\n\r\v\f'))
chars=[c for c in chars if ord(c)<65534 and ord(c)>31]
faces=[ImageFont.truetype('C:/Windows/Fonts/'+name,62)for name in ('msyhbd.ttc','arialbd.ttf','arialbi.ttf')]
side=2048
im=Image.new('L',(side,side));pen=ImageDraw.Draw(im);x=y=0;items=[]
for i,c in [(j,c)for j in (0,1)for c in chars if j==0 or ord(c)<127]:
 face=faces[(i+1) if ord(c)<127 else 0];a,b,r,d=face.getbbox(c,anchor='ls')
 advance=face.getlength(c);width=r-a+6
 if x+width>side:x=0;y+=90
 assert y+90<=side
 pen.text((x+3-a,y+63),c,fill=255,font=face,anchor='ls')
 items.append((ord(c)+i*65536,x,y,width,a-3,advance))
 x+=width+1
with open('Content/Drive/Type.bin','wb') as f:
 f.write(struct.pack('ii',side,len(items)))
 for entry in items:f.write(struct.pack('iiiiif',*entry))
 f.write(im.tobytes())
print('Font atlas',len(items),y+90)
