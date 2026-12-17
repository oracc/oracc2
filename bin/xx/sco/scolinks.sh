#!/bin/sh
grep '#lnk' 02pub/atf-data.tab | cut -d'@' -f1 | sort -t: -k2 >01bld/lists/have-lnk.lst
grep ':[PX]' 01bld/lists/have-lnk.lst >01bld/lists/need-txh.lst
scolinks <01bld/lists/have-lnk.lst >scolinks.xml 2>01tmp/scolinks.log
