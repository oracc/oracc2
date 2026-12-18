#!/bin/sh
. ${ORACC}/bin/odo-func.sh
odo_odo $0 $*
[ -r 01bld/cancel ] && exit 1
odo_time web installation begins ...

webdir=01bld/www  ; rm -fr $webdir ; mkdir -p $webdir

#p3-translangs.sh >01tmp/translangs
cut -f3 02pub/atf-data.tab | tr ' ' '\n' | sort -u | grep ^. >01tmp/translangs

otl=`oraccopt . outline-special-list-name`

if [ "$otl" != "" ]; then
    if [ -r 00lib/$otl ]; then
	echo processing 00lib/$otl
	lx -p `oraccopt` 00lib/$otl | cut -d@ -f1 >$webdir/lists/$otl
	chmod o+r $webdir/lists/$otl
    else
	echo no such file 00lib/$otl
    fi
fi

odo-web-lists.sh $webdir/lists

if [ -d 01bld/lists ]; then
    cp -f 01bld/lists/sans* 01bld/lists/with* $webdir/lists
fi

if [ -r 01bld/lists/outlined.lst ]; then
    cp -f 01bld/lists/outlined.lst $webdir/lists
fi

if [ -r 00lib/xmdoutline.xsl ]; then
    sed "s#@@ORACC@@#$ORACC#g" <00lib/xmdoutline.xsl >$webdir/xmdoutline.xsl
fi

# This should be reimplemented with CSS variables
odo-colours.plx $webdir

odo-project.sh

odo-weblive.plx | /bin/sh -s

odo_time ... web installation ends
