#!/bin/sh
. ${ORACC}/bin/odo-func.sh
odo_odo $0 $*

[ -r 01bld/cancel ] && exit 1

umask 0022

grep -v 'p$' 02pub/atf-data.tab | pqxpand -qr xtf >01bld/lists/have-xtf.lst

#o2-lst.plx #6: lemindex_list; list of xtf results from have-lem.atf
#which is based on ATF #lem-lines (moved from lx-lists.sh where
#have-lem.lst is created)
lxd=01bld/lists
cat $lxd/have-lem.lst | pqxpand -qr xtf >$lxd/lemindex.lst

#replacement for o2-xtfindex.plx
xtflst=01bld/lists/xtfindex.lst
cut -f1 02pub/atf-data.tab | pqxpand -qr xtf | sort -t: -k2 >$xtflst
if [ ! -s $xtflst ]; then
    rm -f $xtflst
fi

if [ -s 01bld/lists/txtindex.lst ]; then
    mkdir -p 02pub/lem
    mkdir -p 02pub/tra
    echo qindex qlemx ${odo_proj} 01bld/lists/txtindex.lst
    qlemx -p ${odo_proj} <01bld/lists/txtindex.lst
    echo qindex qtrax ${odo_proj} 01bld/lists/txtindex.lst
    cut -d@ -f1 01bld/lists/txtindex.lst | qtrax -p ${odo_proj}
fi

# Are these still necessary? or useful?
wid2err <01bld/lists/have-xtf.lst >01bld/wid2err.tab
wid2lem <01bld/lists/have-lem.lst >01bld/wid2lem.tab

if [ -s 01bld/lists/xtfindex.lst ]; then
    wmapx -i 01bld/lists/xtfindex.lst -p ${odo_proj}
    scolinks.sh
    [ -s 01bld/lists/need-txh.lst ] && xtf2txh -b  <01bld/lists/need-txh.lst
    xsltproc -o 01bld/lists/has-sources.lst $ORACC/lib/scripts/lst-sources.xsl  01bld/linkbase.xml
elif [ -s 01bld/lists/proxy-atf.lst ]; then
    sort -t: -k2 -o 01bld/lists/proxy-atf.lst 01bld/lists/proxy-atf.lst
    wmapx -i 01bld/lists/proxy-atf.lst -p ${odo_proj}
fi

bgmx -p ${odo_proj} <01bld/lists/lemindex.lst

#
# TODO: reimplementation of score handling in o2-xtf.sh based on
# o2/bin/xx/sco tools
#

dir=$ORACC/pub/${odo_proj}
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
