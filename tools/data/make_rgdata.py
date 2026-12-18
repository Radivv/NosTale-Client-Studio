# Builds RGData/*.txt from unpacked game files (NSgtdData + NSlangData_<LANG>), see tools/data/nosx.py
# Usage: python make_rgdata.py <gtd_dir> <lang_dir> <out_dir> [lang code: uk|pl|de|fr|es|it|cz|tr, default uk]
# The English client uses the code 'uk' in its file names; put its output in RGData\ and other languages in RGData\<code>\
import sys,os,re
gtd,lang,out=sys.argv[1:4]
LC=sys.argv[4] if len(sys.argv)>4 else 'uk'   # language of the _code_<LC>_*.txt files
ENC={'pl':'cp1250','cz':'cp1250','tr':'cp1254'}.get(LC,'cp1252')
os.makedirs(out,exist_ok=True)
def L(name):
    d={}
    for line in open(os.path.join(lang,name.replace('_code_pl_','_code_%s_'%LC)),'rb').read().decode(ENC,'replace').replace('\r','\n').split('\n'):
        if '\t' in line:
            k,v=line.split('\t',1); d[k.strip()]=v.strip()
    return d
def recs(name):
    txt=open(os.path.join(gtd,name),'rb').read().decode('cp1250','replace').replace('\r','\n')
    cur=None
    for line in txt.split('\n'):
        f=line.strip().split('\t')
        if f[0]=='VNUM':
            if cur: yield cur
            cur={'VNUM':f[1:]}
        elif cur is not None and f[0]: cur.setdefault(f[0],f[1:])
    if cur: yield cur
def clean(s): return s.replace('\t',' ').strip()
n=L('_code_pl_Item.txt')
with open(os.path.join(out,'items.txt'),'w',encoding='utf-8') as o:
    o.write('# vnum\tprice\tname\n')
    for r in recs('Item.dat'):
        nm=n.get((r.get('NAME') or [''])[0],'')
        if nm: o.write(f"{r['VNUM'][0]}\t{r['VNUM'][1] if len(r['VNUM'])>1 else 0}\t{clean(nm)}\n")
n=L('_code_pl_monster.txt')
with open(os.path.join(out,'monsters.txt'),'w',encoding='utf-8') as o:
    o.write('# vnum\tlevel\tname\n')
    for r in recs('monster.dat'):
        nm=n.get((r.get('NAME') or [''])[0],'')
        if nm: o.write(f"{r['VNUM'][0]}\t{r.get('LEVEL',['0'])[0]}\t{clean(nm)}\n")
n=L('_code_pl_quest.txt')
with open(os.path.join(out,'quests.txt'),'w',encoding='utf-8') as o:
    o.write('# vnum\tname\n')
    for r in recs('quest.dat'):
        nm=n.get((r.get('DESC') or [''])[0],'') or n.get((r.get('TITLE') or [''])[0],'')
        if nm: o.write(f"{r['VNUM'][0]}\t{clean(nm)}\n")

n=L('_code_pl_Skill.txt')
with open(os.path.join(out,'skills.txt'),'w',encoding='utf-8') as o:
    o.write('# vnum\tcastId\tname\n')
    for r in recs('Skill.dat'):
        nm=n.get((r.get('NAME') or [''])[0],'')
        ty=r.get('TYPE') or ['0','0']
        if nm: o.write(f"{r['VNUM'][0]}\t{ty[1] if len(ty)>1 else 0}\t{clean(nm)}\n")
n=L('_code_pl_Card.txt')
with open(os.path.join(out,'cards.txt'),'w',encoding='utf-8') as o:
    o.write('# id\t0\teffect name\n')
    for r in recs('Card.dat'):
        nm=n.get((r.get('NAME') or [''])[0],'')
        if nm: o.write(f"{r['VNUM'][0]}\t0\t{clean(nm)}\n")

# looks.txt: slot (EquipmentSlot from INDEX) + vnum + name - for the fitting room and wardrobe
n=L('_code_pl_Item.txt')
with open(os.path.join(out,'looks.txt'),'w',encoding='utf-8') as o:
    o.write('# slot\tvnum\tname  (0 weapon, 1 armor, 2 hat, 5 secondary weapon, 9 mask, 10 fairy, 13 suit, 14 costume hat, 15 weapon skin, 16 wings)\n')
    for r in recs('Item.dat'):
        idx=r.get('INDEX') or []
        if len(idx)<4: continue
        slot=idx[3]
        if slot not in ('0','1','2','5','9','10','13','14','15','16'): continue
        nm=n.get((r.get('NAME') or [''])[0],'')
        if nm: o.write(f"{slot}\t{r['VNUM'][0]}\t{clean(nm)}\n")

# monster_info.txt: vnum, level, drop "vnum:chance:amount;..." (chance in 1/1000 %)
with open(os.path.join(out,'monster_info.txt'),'w',encoding='utf-8') as o:
    o.write('# vnum\tlevel\tdrop (vnum:chance:amount;...)\n')
    for r in recs('monster.dat'):
        it=r.get('ITEM') or []
        drops=[]
        for i in range(0,len(it)-2,3):
            v=it[i]
            if v in ('-1',''): break
            drops.append(f"{v}:{it[i+1]}:{it[i+2]}")
        o.write(f"{r['VNUM'][0]}\t{(r.get('LEVEL') or ['0'])[0]}\t{';'.join(drops)}\n")

# maps.txt: map number from-to + name (MapIDData.dat)
n=L('_code_pl_MapIDData.txt')
txt=open(os.path.join(gtd,'MapIDData.dat'),'rb').read().decode('cp1250','replace').replace('\r','\n')
with open(os.path.join(out,'maps.txt'),'w',encoding='utf-8') as o:
    o.write('# from\tto\tname\n')
    for line in txt.split('\n'):
        f=line.strip().split()
        if len(f)>=5 and f[0].isdigit() and f[1].isdigit() and f[4] in n:
            o.write(f"{f[0]}\t{f[1]}\t{clean(n[f[4]])}\n")
