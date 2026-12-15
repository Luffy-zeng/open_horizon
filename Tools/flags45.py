"""Bake the two authored coverage maps in Blender UV order to sRGB UE assets."""
import numpy as np
from pathlib import Path
from PIL import Image
for src,base,ink in [('sysu',[.79,.797,.798],[.002,.085,.051]),('star',[.54,.0013,.0062],[.96,.67,.015])]:
 alpha=np.load(Path('../map/Campus_Heritage/assets/monument45')/(src+'.npy'))[::-1,:,None].astype('f')/255
 lin=np.array(base)*(1-alpha)+np.array(ink)*alpha
 srgb=np.where(lin<=.0031308,12.92*lin,1.055*np.power(lin,1/2.4)-.055)
 Image.fromarray((srgb*255+.5).astype('uint8')).save('QA/'+src+'45.png')
 print('flag',src,lin.shape)
