# Packt das Paket fuer die Homepage: python3 Source/paket.py (nach build.py)
import os,zipfile
R=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
with zipfile.ZipFile(R+'/CC COW-TION.zip','w',zipfile.ZIP_DEFLATED) as z:
    i=zipfile.ZipInfo('CC COW-TION/CC COW-TION.amxd',(2026,12,31,12,0,0)); i.external_attr=0o100644<<16; i.compress_type=zipfile.ZIP_DEFLATED; i.create_system=3; z.writestr(i,open(R+'/CC COW-TION.amxd','rb').read())
print(os.path.getsize(R+'/CC COW-TION.zip'),'Bytes')
