#!/usr/bin/env python3
"""Makes content/places.tsv, the table the app searches and names positions with, from GeoNames (CC BY 4.0).

  python -I tools/make-places.py <folder>

The folder holds cities5000.zip, admin1CodesASCII.txt and countryInfo.txt from https://download.geonames.org/export/dump/

  #SE<TAB>Sweden                                                       a country
  Gothenburg<TAB>gothenburg|goteborg|...<TAB>SE<TAB>Vastra Gotaland<TAB>57707<TAB>11967      a place, the largest first;
                                                                       the position in thousandths of a degree"""
import os
import sys
import unicodedata
import zipfile

SRC = sys.argv[1]
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "content", "places.tsv")
LEAVE_OUT = {"PPLX", "PPLH", "PPLQ", "PPLW", "PPLCH"}       # parts of a city, and places that are no more
PLAIN = str.maketrans({"ø": "o", "ł": "l", "đ": "d", "ð": "d", "þ": "th", "æ": "ae", "œ": "oe", "ß": "ss", "ı": "i", "’": "'", "ʻ": "'", "`": "'", "ŋ": "n", "ħ": "h"})
OK = set("abcdefghijklmnopqrstuvwxyz0123456789 ()")


def fold(s):
    s = unicodedata.normalize("NFKD", s.lower().translate(PLAIN))
    return "".join(c for c in s if not unicodedata.combining(c)).replace("-", " ").replace("'", "").replace(".", "").strip()


def read(name):
    return open(os.path.join(SRC, name), encoding="utf-8").read().splitlines()


countries = {c[0]: c[4] for c in (l.split("\t") for l in read("countryInfo.txt") if l and l[0] != "#")}
regions = {c[0]: c[1] for c in (l.split("\t") for l in read("admin1CodesASCII.txt"))}
rows = []
for l in zipfile.ZipFile(os.path.join(SRC, "cities5000.zip")).read("cities5000.txt").decode("utf-8").splitlines():
    c = l.split("\t")
    if c[7] in LEAVE_OUT:
        continue
    pop = int(c[14] or 0)
    keys = [fold(c[1]), fold(c[2])]
    if pop >= 50000:                                        # what it is called elsewhere: Göteborg, München, Kopenhagen
        keys += sorted({fold(a) for a in c[3].split(",") if 4 <= len(a) <= 24 and a[0].isupper() and not a.isupper() and "'" not in a})
    keys = [k for k in dict.fromkeys(keys) if k and set(k) <= OK]
    keep = keys[:1]                                         # its own name stays as it is: core/places.c puts a full match of it first
    for k in keys[1:]:                                          # one that only goes on where another ends adds nothing worth its room
        if not any(o.startswith(k) for o in keep):
            keep = keep[:1] + [o for o in keep[1:] if not k.startswith(o)] + [k]
    rows.append((-pop, "\t".join((c[1], "|".join(keep), c[8], regions.get(c[8] + "." + c[10], ""), str(round(float(c[4]) * 1000)), str(round(float(c[5]) * 1000))))))
rows.sort()
os.makedirs(os.path.dirname(OUT), exist_ok=True)
with open(OUT, "w", encoding="utf-8", newline="\n") as f:
    f.write("".join("#%s\t%s\n" % x for x in sorted(countries.items())))
    f.write("".join(r[1] + "\n" for r in rows))
print(len(rows), "places,", os.path.getsize(OUT) // 1024, "kB")
