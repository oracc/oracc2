NEW GLOSSARY PROCESSING ARCHITECTURE UNDER GX AND FRIENDS
=========================================================

Data Sources
============

SIG -- token lists are accessed based on atf-data.tab; because
       atf-data.tab has already handled proxies, search, and umbrella
       texts there is no need to special case any of these in gx.

       L2's project.sig is replaced by 02pub/ltok.tpc which is in
       slightly different format; siglangx can read the .tpc format
       and does the work of l2p1-slice.plx as well as returning a list
       of languages for processing.

       'siglangx -st' writes files 01bld/LANG/xtf.tpc for each of the
       languages it finds in 02pub/ltok.tpc.

GLO -- glosigx -g reads 00lib/*.glo and writes 01bld/LANG/glo.sig

CBD -- gx 00lib/LANG.glo writes 01bld/LANG/LANG.cbd

XML -- sigglox reads 01bld/LANG/xtf.tpc; if project config
       cbd-with-all='yes' it also reads 01bld/LANG/glo.sig and uses
       the union of both sig sets to create 01bld/LANG/LANG.xml.

       This replaces the L2 union.sig step.

ART -- gx -k -m reads 01bld/LANG/LANG.xml and merges additional data
       for each article from 01bld/LANG.cbd; it also adds instance
       data from 02pub/tokl.tpc; it writes 01bld/LANG/articles.xml
