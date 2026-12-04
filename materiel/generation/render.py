import fitz,sys,os
for s,o in zip(sys.argv[1::2],sys.argv[2::2]):
    d=fitz.open(s); d[0].get_pixmap(dpi=400).save(o)
