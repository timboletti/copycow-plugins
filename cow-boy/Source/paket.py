# Packt das Paket fuer die Homepage: python3 Source/paket.py (nach build.py und docs/pdf.py en)
import os,subprocess,shutil,zipfile
R=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
subprocess.run(['python3',R+'/Source/configs.py'],check=True); z=zipfile.ZipFile(R+'/CC COW-BOY.zip','w',zipfile.ZIP_DEFLATED)
def add(src,dst,x=False):
    i=zipfile.ZipInfo('COW-BOY/'+dst,(2026,12,31,12,0,0)); i.external_attr=(0o100755 if x else 0o100644)<<16; i.compress_type=zipfile.ZIP_DEFLATED; i.create_system=3; z.writestr(i,open(src,'rb').read())
shutil.copy(R+'/build/CC COW-BOY.amxd',R+'/CC COW-BOY.amxd'); add(R+'/CC COW-BOY.amxd','CC COW-BOY.amxd'); add(R+'/Source/Set up COW-BOY.command','Set up COW-BOY.command',True); add(R+'/docs/COW-BOY Manual.pdf','COW-BOY Manual.pdf')
C=R+'/build/Plug-In Configurations'
for d,_,fs in sorted(os.walk(C)):
    for f in sorted(fs): add(d+'/'+f,'Knob lists/'+os.path.relpath(d+'/'+f,C))
z.close(); print(len(zipfile.ZipFile(R+'/CC COW-BOY.zip').namelist()),'Dateien',os.path.getsize(R+'/CC COW-BOY.zip'))
