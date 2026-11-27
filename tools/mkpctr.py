#!/usr/bin/env python3
"""(0.45) core/v3d_pctr_names.h from Linux's drivers/gpu/drm/v3d/v3d_perfmon.c
(its v3d_v42_performance_counters table): python3 tools/mkpctr.py v3d_perfmon.c"""
import re, sys
src = open(sys.argv[1]).read()
start = src.index('v3d_v42_performance_counters[] = {')
blk = src[start:src.index('};', start)]
ents = re.findall(r'\{"([^"]*)", "([^"]*)", "([^"]*)"\}', blk)
out = ['/* (0.45) V3D 4.2\'s %d performance counter events, from Linux\'s' % len(ents),
       '   v3d_perfmon.c (v3d_v42_performance_counters; GPL-2.0+, Copyright (C)',
       '   2021 Raspberry Pi). The event number is the index. As one string of',
       '   "name\\0description\\0" pairs: the module isn\'t relocated, so no table',
       '   of pointers. Made by tools/mkpctr.py; don\'t edit. */', '',
       '#if V3D_PCTR_EVENTS != %d' % len(ents), '#error V3D_PCTR_EVENTS', '#endif', '',
       'static const char v3d_pctr_names[] =']
for cat, name, desc in ents:
    out.append('  "%s\\0" "%s\\0"' % (name, desc.replace('\\', '\\\\').replace('"', '\\"')))
out[-1] += ';'
open('core/v3d_pctr_names.h', 'w').write('\n'.join(out) + '\n')
print(len(ents), "events")
