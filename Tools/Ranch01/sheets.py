"""Local visual review from sealed receipt, reopened packages and ArtLab captures."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import csv,json,sys,os
root,out=map(Path,sys.argv[1:3])
def folder(name):
    return Path((root/(name+'.txt')).read_text(encoding='utf-8-sig').strip())
src=folder('Render')
audit=json.loads((folder('Audit')/'result.json').read_text())
seen=json.loads((src/'result.json').read_text())
items=list(csv.DictReader((root/'Expected.csv').read_text(encoding='utf-8-sig').splitlines()))
paths={Path(p).name:Path(p) for p in json.loads((root/'approved.json').read_text())}
font=ImageFont.truetype('segoeui.ttf',19)
for angle in ['front','side','rear','reference']:
    image=Image.new('RGB',(1710,5*350),'#15201d')
    draw=ImageDraw.Draw(image)
    for i,row in enumerate(items):
        x,y=i%3*570,i//3*350
        key=row['ID']+'-'+row['Revision']
        num=row['ID'][-3:]
        f=paths[key]/'front.jpg' if angle=='reference' and key in paths else src/(num+'_'+angle+'.png')
        item=audit.get(key,{})
        ok=item.get('triangles') and seen.get(key,{}).get('triangles')==item['triangles']
        if f.is_file():
            with Image.open(f) as im:
                im.thumbnail((560,314),Image.Resampling.LANCZOS)
                image.paste(im,(x+(570-im.width)//2,y+3))
        draw.text((x+9,y+318),f"{num}   {row['Name']}   {row['Revision']}    /    "+(angle if ok and f.exists() else 'CHECK FAILED'),fill='#f1e6cd',font=font)
    image.save(out/(angle+'.jpg'),quality=94,subsampling=0)
(out/'index.html').write_text('<meta charset=utf-8><title>Ranch 01 · ArtLab</title><style>body{background:#15201d;color:linen;font:18px system-ui;margin:20px}a{color:wheat}img{width:min(1710px,100%)}</style><h1>Ranch 01 · ArtLab</h1>Rider eye 1.45 m · front view 24.7 m from pivot. Studio references use their original cameras.<p>'+ ' &nbsp; '.join(f'<a href="#{a}">{a.title()}</a>' for a in ['front','side','rear','reference'])+''.join(f'<h2 id="{a}">{a.title()}</h2><a href="{a}.jpg"><img src="{a}.jpg"></a>' for a in ['front','side','rear','reference']),encoding='utf8')
print(out)
