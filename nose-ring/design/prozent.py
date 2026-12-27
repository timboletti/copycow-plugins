# the four values next to the range switch, one below the other
from lib import *
o=Image.new('RGBA',(64,28*4))
for i in range(4):
    c=Image.new('RGB',(64,28),(255,255,255)); word(c,f"{i+1}00%",16,7,11.5,(0,0,0),30); a=c.convert('L').point(lambda v:255-v); f=Image.new('RGBA',c.size,(*INK,0)); f.putalpha(a); o.paste(f,(0,28*i))
o.save('../../nosering/assets/prozent.png')
