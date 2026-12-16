#!/bin/bash
#set -x
. ${ORACC}/bin/odo-func.sh
odo_odo $0 $*

p=${odo_proj}
dwww=${ORACC_BUILDS}/$p/02www/cbd
shopt -s nullglob
for a in 01bld/www/cbd/* ; do    
    d=`basename $a`
    dbld=${ORACC_BUILDS}/$p/01bld/www/cbd/$d
    (cd $dwww ;
     echo Installing glossaries in `pwd`
     if [ -d $d ]; then
	 mv -v $d x$d ; mv -v $dbld . ; rm -fr x$d
     else
	 mv -v $dbld .
     fi)
done

for a in `cat 01tmp/odo-glo-langs`; do
    if [ -r 02www/cbd/$a/summaries.html ]; then
	sums="$sums 02www/cbd/$a/summaries.html"
    fi
done
echo "oid index from summaries $sums"
xsltproc ${ORACC_BUILDS}/lib/scripts/oid-cbd.xsl $sums >02pub/oid-index.tab
