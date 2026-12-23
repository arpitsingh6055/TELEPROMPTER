# worst case of text on the glass, over pure white and pure black, at the clearest setting and at the default
import re
import sys
from pathlib import Path
lowest = 99
s=(Path(__file__).resolve().parents[2] / 'app' / 'teleprompter.cpp').read_text(encoding='utf-8')
n=lambda x:float(x.strip().rstrip('f'))
def cols(t): return [tuple(n(q) for q in m.split(',')) for m in re.findall(r'\{([^{}]*)\}',t)]
th={}
i=s.index('THEMES[5] = {')
for l in s[i:].split('\n')[1:6]:
    name=re.search(r'L"(\w+)"',l)[1]; c=cols(l[l.index(','):].rstrip(',;}')+'}'); th[name]=c+[float(re.search(r'(\d)\}',l[::-1][:0] or l.rstrip(',;')[-4:])[1])]
inks={m[1]:cols(m[2]) for m in re.finditer(r'\{(L"\w+"), (\{[^{}]*\}, \{[^{}]*\})\}',s[s.index('INKS[5]'):s.index('struct Theme')])}
over=lambda f,b,a:tuple(x*a+y*(1-a) for x,y in zip(f,b))
lin=lambda v:v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4
L=lambda c:.2126*lin(c[0])+.7152*lin(c[1])+.0722*lin(c[2])
def cr(a,b): a,b=sorted((L(a),L(b)),reverse=True); return (a+.05)/(b+.05)
for name,c in th.items():
    top,low,ga,gb,acc,fa,fb,on=c[:8]; light=c[-1]
    for alpha in (.80,.86):
        worst={}
        for page in ((1,1,1),(0,0,0)):
            for base,g,sheen in ((top,ga,0),(top,ga,.05 if not light else .55),(low,gb,0),(top,gb,0),(low,ga,0)):
                for ge in (0,g[3]):
                    bg=over(base[:3],page,alpha); bg=over(g[:3],bg,ge); bg=over((1,1,1),bg,sheen); bgp=over((.06,.06,.09) if light else (1,1,1),bg,.055+.09)
                    fg=(.06,.06,.09) if light else (1,1,1)
                    t={'heading':cr(acc[:3],bg),'label .84 in panel':cr(over(fg,bgp,.84),bgp),'faint .80 in panel':cr(over(fg,bgp,.80),bgp)}
                    if sheen: t={'tab .86':cr(over(fg,bgp,.86),bgp)}
                    else: t.update({'ink '+k[2:-1]:cr(v[int(light)][:3],bg) for k,v in inks.items()})
                    for k,v in t.items(): worst[k]=min(worst.get(k,99),v)
        w=sorted(worst.items(),key=lambda x:x[1]); print(f'{name:9}{alpha}', '  '.join(f'{k} {v:.1f}' for k,v in w[:5])); lowest=min(lowest,w[0][1])
    print('          on the coloured button',round(min(cr(on[:3],fa[:3]),cr(on[:3],fb[:3])),1))
# the coloured sections: headings in the colour of the section, and words on the coloured block
stage=(Path(__file__).resolve().parents[2] / 'app' / 'stage.h').read_text(encoding='utf-8'); k=stage.index('PALETTES[5] = {'); found=0
for l in stage[k:].split('\n')[1:6]:
    a,b,on,dark,bright=cols(l); found+=1; worst=99
    for name,c in th.items():
        top,low,ga,gb=c[:4]; light=c[-1]; head=dark if light else bright
        for alpha in (.80,.86):
            for page in ((1,1,1),(0,0,0)):
                for base,g in ((top,ga),(low,gb),(top,gb),(low,ga)):
                    for ge in (0,g[3]): worst=min(worst,cr(head[:3],over(g[:3],over(base[:3],page,alpha),ge)))
    block=min(cr(over(on[:3],q[:3],.85),q[:3]) for q in (a,b)); print(f'section {found}: heading {worst:.1f}, on the block {block:.1f}'); lowest=min(lowest,worst,block)
assert found==5
print('lowest', round(lowest, 2), 'PASS' if lowest >= 4.5 else 'FAIL')
sys.exit(lowest < 4.5)
