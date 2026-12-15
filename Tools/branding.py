"""Original Android launcher assets using the three-stripe campus racing emblem."""
from pathlib import Path
from PIL import Image, ImageFont, ImageDraw
base=Path('Build/Android/res')
ink=(7,15,26)
def emblem(draw,x,y,scale):
 for i,color in enumerate(((58,235,239),(168,247,27),(225,255,64))):
  a=x+scale*(i*24-12)
  draw.polygon([(a,y-35*scale),(a+18*scale,y-35*scale),(a-10*scale,y+35*scale),(a-28*scale,y+35*scale)],fill=color)
for density,dim in (('',192),('-ldpi',36),('-mdpi',48),('-hdpi',72),('-xhdpi',96),('-xxhdpi',144),('-xxxhdpi',192)):
 folder=base/('drawable'+density)
 folder.mkdir(exist_ok=True,parents=True)
 icon=Image.new('RGB',(768,768),ink)
 pen=ImageDraw.Draw(icon)
 for j in range(768):
  pen.line((0,j,768,j),fill=(7,15+int((1-j/768)**2*21),26+int((1-j/768)**2*20)))
 emblem(pen,378,384,6.2)
 icon.resize((dim,dim),Image.Resampling.LANCZOS).save(folder/'icon.png')
screen=Image.new('RGB',(1440,810),'black')
pen=ImageDraw.Draw(screen)
emblem(pen,713,332,1.57)
pen.text((720,458),'Horizon',fill='#f0f7ff',font=ImageFont.truetype('C:/Windows/Fonts/arialbi.ttf',64),anchor='mm')
pen.text((720,527),'中山大学   /   南校园',fill='#cffb34',font=ImageFont.truetype('C:/Windows/Fonts/msyhbd.ttc',25),anchor='mm')
screen.save(base/'drawable/splashscreen_landscape.png')
