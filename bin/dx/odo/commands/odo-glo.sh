#!/bin/dash
. ${ORACC}/bin/odo-func.sh
odo_odo $0 $*

project=$odo_proj
odo_time glossaries begin ...
grep -v '' 02pub/l.tpc >01tmp/l.sig
rm -f 01tmp/sig-langs
rm -f 01log/gx.log
siglangx 01tmp/l.sig | sed 's/qpn-.*$/qpn/' | sort -u >01tmp/sig-langs
echo qpn >01tmp/glo-langs
set 00lib/*.glo
if [ "$1" != "00lib/*.glo" ]; then
    for a in $* ; do
	/bin/echo -n $a | cut -d/ -f2 | cut -d. -f1 >>01tmp/glo-langs
    done
fi
sort -u 01tmp/glo-langs 01tmp/sig-langs | grep -v qpn- >01tmp/odo-glo-langs

if [ -s 01tmp/odo-glo-langs ]; then
    for a in `cat 01tmp/odo-glo-langs` ; do mkdir -p 01bld/$a ; done
    glosigx -s >01tmp/glo.sig
    sigglox -a 01tmp/glo.sig -p $odo_proj 01tmp/l.sig
    for a in `grep -v qpn- 01tmp/sig-langs` ; do
	awp=01bld/$a/articles-with-periods.xml
	if [ -r 00lib/$a.glo ]; then
	    g="-m 00lib/$a.glo"
	else
	    g=""
	fi
	echo gx -K $g -k -o $awp 01bld/$a/$a.sgl
	gx -L01log/gx.log $g -K -k -o - 01bld/$a/$a.sgl >$awp
	if [ -s $awp ]; then
	    xsltproc -o $awp $oscripts/gx-letters.xsl $awp
	    xsltproc $oscripts/gx-letter-lists.xsl $awp >01bld/$a/letter_ids.tab
	    xsltproc $oscripts/gx-toc-banner.xsl $awp >01bld/$a/toc-banner.xml
	    xsltproc $oscripts/gx-summaries.xsl $awp >01bld/$a/summaries.xml
	    cbdd=02pub/cbd/$a
	    mkdir -p $cbdd
	    echo qcbdx -p $project -l $a $awp
	    qcbdx -p $project -l $a $awp
	    cp 01bld/$a/letter_ids.tab 01bld/$a/L*.lst $cbdd
	fi
    done
    gx-html.sh
    odo-glo-web.sh
fi
odo_time ... glossaries end
