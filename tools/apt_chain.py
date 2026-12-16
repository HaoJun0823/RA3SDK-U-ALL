# SPDX-License-Identifier: GPL-3.0-only
from settings import *
import csv
lookup={}
def mount(cfg,seen):
    if cfg in seen:return
    seen.add(cfg)
    for line in cfg.read_text().splitlines():
        op,_,arg=line.strip().partition(' ')
        path=cfg.parent/arg.strip('"')
        if op=='add-config':mount(path,seen)
        if op=='add-big' and path.exists():
            for k,o,n in listing(path):
                if k.startswith(b'data\\aptui\\'):lookup.setdefault(k,path)
mount(ra.parent/'RA3_english_1.12.SkuDef',set())
