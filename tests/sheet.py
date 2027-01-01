# Puts all rendered pages on one sheet
import glob, sys
from PIL import Image
f=sorted(glob.glob('shots/*.png')); n=4
im=Image.new('RGB',(n*490,((len(f)+n-1)//n)*280),(30,30,30))
for i,p in enumerate(f): im.paste(Image.open(p).resize((480,270),0),((i%n)*490,(i//n)*280))
im.save(sys.argv[1])
