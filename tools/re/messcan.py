"""Count #commands and %escapes across WAMES.pak:n2mes*.mes vs what src/script.c handles.
usage: WA_GAME=<game dir> py -3 messcan.py"""
import struct, collections, re, pak
names = "STOP setp ev_lie_sub ev_lie_add ev_love_sub ev_love_add ev_love_sub_type ev_love_add_type ev_exp_add ev_krm_lie ev_krm_set ev_krm_sub ev_krm_add ev_hp_half ev_hp_set ev_hp_sub ev_hp_add ev_day_set ev_day_add ev_day_add_set event rain snow snowex snowex_wait snowex_stop snowex_start rain_wait rain_stop rain_start snow_wait snow_stop snow_start pcm pcml pcmf pcms pmus pmuss mus muss wait kwait pwait twait doki toff ton settime poff pon selmess selmessex hg hgex mhg mhgex movehg poshg eg egex meg megex moveeg poseg bg bgy bgx bgex mbg mbgex bgplace movebg posbg kg kgc mkg mkgc setkg name mon moff damy".split()
names.sort(key=len, reverse=True)
handled = set("bg bgex doki eg egex ev_day_add ev_day_add_set ev_day_set ev_exp_add ev_hp_add ev_hp_half ev_hp_set ev_hp_sub ev_krm_add ev_krm_lie ev_krm_set ev_krm_sub ev_lie_add ev_lie_sub ev_love_add ev_love_add_type ev_love_sub ev_love_sub_type hg hgex kg kgc kwait mbg meg mhg mkg mkgc moff mon mus muss name pcm pcmf pcml pcms pmus pmuss poff pon pwait rain rain_start rain_stop selmess selmessex setkg setp settime snow snow_start snow_stop snowex snowex_start snowex_stop toff ton twait wait".split())
approx = {'pcmf','pcml','pcms','pmuss','pwait','twait','kwait','ton','toff','pon','poff','mbg','meg','mhg','mkg','mkgc','kgc','doki'}
use = collections.Counter(); ex = {}; pct = collections.Counter(); files = 0
d, es = pak.entries('WAMES.pak')
for n in sorted(es):
    if not n.endswith('.mes') or es[n][0] < 8: continue
    b = pak.load('WAMES.pak', n); files += 1
    i = 0
    while i < len(b):
        c = b[i]
        if 0x81 <= c <= 0x9f or 0xe0 <= c <= 0xfc: i += 2; continue
        if c == ord('#'):
            s = b[i+1:i+24].decode('latin1')
            m = next((k for k in names if s.startswith(k)), None)
            if m:
                use[m] += 1
                ex.setdefault(m, '%s: #%s' % (n, re.sub(r'[^\x20-\x7e]', '.', s[:22])))
            else:
                use['?' + s[:6]] += 1
        elif c == ord('%'):
            pct[b[i:i+6].decode('latin1')] += 1
        i += 1
print('mes files', files)
for k, v in sorted(use.items(), key=lambda x: -x[1]):
    st = 'unhandled' if k not in handled else ('approx' if k in approx else 'ok')
    print('%-18s %6d  %-9s %s' % (k, v, st, ex.get(k, '')))
print('percent escapes:', pct.most_common(15))
