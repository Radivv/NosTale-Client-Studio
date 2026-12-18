# Builds the multilingual user guide: docs/site/index.html (one self-contained page).
# Text lives in content_a.py (pl, en, de) and content_b.py (fr, es, it); window titles come from examples/.
import json,glob,os,sys,html
HERE=os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0,HERE)
from content_a import C as A
from content_b import C as B
C={**A,**B}
LANGS=["en","pl","de","fr","es","it"]
R=os.path.join(HERE,'..','..','examples')
tr={c:(json.load(open(f"{R}/RGLang/{c}.json",encoding="utf-8"))["strings"] if c!="en" else {}) for c in LANGS}
wins={}
for f in glob.glob(f"{R}/RGWindows/*.json"):
    d=json.load(open(f,encoding="utf-8")); wins[d["id"]]=d
def T(c,s): return tr[c].get(s,s)
def keylabel(hk,c):
    shift={"pl":"Shift","en":"Shift","de":"Umschalt","fr":"Maj","es":"Mayús","it":"Maiusc"}[c]
    ctrl={"de":"Strg"}.get(c,"Ctrl")
    return hk.replace("SHIFT",shift).replace("CTRL",ctrl).replace("ALT","Alt").replace("NUM","Num ")
cats=[("player",["stats","session","raid_report","drops","quests","bestiary","encyclopedia","skills","item_bar","calculator","event_calendar"]),
      ("server",["achievements","daily","ranking","poll","login_calendar","fortune_wheel","upgrade_manager","sp_perfection","betting","admin"]),
      ("look",["fitting_room","wardrobe","settings"]),
      ("tools",["controls","inspector","packets","showcase","upgrade","server_demo"]),
      ("auto",["party","buffs","event_bar","toasts","boss_alert","achievement_popup","tip","news","tutorial","item_tooltip"])]
catname={"pl":["Dla gracza","Funkcje serwera","Wygląd i ustawienia","Narzędzia","Pokazują się same"],
 "en":["For players","Server features","Look and settings","Tools","Appear by themselves"],
 "de":["Für Spieler","Server-Funktionen","Aussehen und Einstellungen","Werkzeuge","Erscheinen von selbst"],
 "fr":["Pour les joueurs","Fonctions serveur","Apparence et réglages","Outils","S'affichent seules"],
 "es":["Para jugadores","Funciones del servidor","Aspecto y ajustes","Herramientas","Aparecen solas"],
 "it":["Per i giocatori","Funzioni del server","Aspetto e impostazioni","Strumenti","Compaiono da sole"]}
data={}
for c in LANGS:
    d=dict(C[c])
    d["cats"]=[{"name":catname[c][i],"items":[{"t":T(c,wins[w]["title"]),"k":keylabel(wins[w].get("hotkey",""),c)} for w in ids if w in wins]} for i,(cid,ids) in enumerate(cats)]
    rows=[]
    for hk_list in (["F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12"],["SHIFT+F%d"%i for i in range(1,10)],["NUM%d"%i for i in range(1,10)]):
        row=[]
        for hk in hk_list:
            w=next((x for x in wins.values() if x.get("hotkey")==hk),None)
            if w: row.append({"k":keylabel(hk,c).replace("Shift+","").replace("Umschalt+","").replace("Maj+","").replace("Mayús+","").replace("Maiusc+",""),"t":T(c,w["title"])})
        rows.append(row)
    d["keys"]=rows
    data[c]=d
tpl=open(os.path.join(HERE,'template.html'),encoding='utf-8').read()
out=tpl.replace("/*DATA*/",json.dumps(data,ensure_ascii=False).replace("</","<\\/"))
dst=os.path.join(HERE,'..','..','docs','site','index.html')
os.makedirs(os.path.dirname(dst),exist_ok=True)
open(dst,'w',encoding='utf-8').write(out)
print(len(out))
