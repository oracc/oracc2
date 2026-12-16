#!/bin/sh
. ${ORACC}/bin/odo-func.sh
odo_odo $0 $*
grep -v 'p$' 02pub/atfdata.tab | cut -d@ -f1 >01bld/lists/have-xtf.lst
cut -d@ -f1 02pub/atfdata.tab >01bld/lists/xtfindex.lst

[ -r 01bld/cancel ] && exit 1

umask 0022

# Are these still necessary?
wid2err <01bld/lists/have-xtf.lst >01bld/wid2err.tab
wid2lem <01bld/lists/have-lem.lst >01bld/wid2lem.tab

if [ -s 01bld/lists/xtfindex.lst ]; then
    sort -t: -k2 -o 01bld/lists/xtfindex.lst 01bld/lists/xtfindex.lst
    wmapper -i 01bld/lists/xtfindex.lst -p $project
    scolinks.sh
    [ -s 01bld/lists/need-txh.lst ] xtf2txh -b  <01bld/lists/need-txh.lst
    xsltproc -o 01bld/lists/has-sources.lst $ORACC/lib/scripts/lst-sources.xsl  01bld/linkbase.xml
elif [ -s 01bld/lists/proxy-atf.lst ]; then
    sort -t: -k2 -o 01bld/lists/proxy-atf.lst 01bld/lists/proxy-atf.lst
    wmapper -i 01bld/lists/proxy-atf.lst -p $project
fi

bigrams -p ${odo_proj} <01bld/lists/lemindex.lst

#
# TODO: reimplementation of score handling in o2-xtf.sh based on
# o2/bin/xx/sco tools
#

dir=$ORACC/pub/$project
(cd 01bld/lists ;
 if [ -r xtfindex.lst ]; then
     lx -u xtfindex.lst '+?' lemindex.lst >txtindex.lst
 elif [ -r lemindex.lst ]; then
     lx -u lemindex.lst > txtindex.lst
 fi
 )

#
# TODO: o2-xml.plx reimplementation
#

tei=`oraccopt . build-tei`
if [ "$tei" = "yes" ]; then
    tei.sh
fi
