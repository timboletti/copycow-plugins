import sys
from PIL import Image
for n in ('metall', 'holz', 'fell', 'milkshake'):
    d = open(f'{sys.argv[1]}/{n}.raw', 'rb').read()
    im = Image.frombytes('RGBA', (len(d) // 4 // 1632, 1632), d)
    o = Image.new('RGBA', im.size, (15, 16, 22, 255)); o.alpha_composite(im)
    o.convert('RGB').save(f'{sys.argv[2]}/{n}.png'); print(n, im.size)
