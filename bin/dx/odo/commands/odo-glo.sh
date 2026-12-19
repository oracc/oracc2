#!/bin/dash
. ${ORACC}/bin/odo-func.sh
odo_odo $0 $*

odo_glo_awp ()
{
    lang=$1
    oga=01bld/$lang/articles-with-periods.xml
    xsltproc $oscripts/gx-letter-lists.xsl $oga >01bld/$lang/letter_ids.tab
    xsltproc $oscripts/gx-toc-banner.xsl $oga >01bld/$lang/toc-banner.xml
    cbdd=02pub/cbd/$lang
    mkdir -p $cbdd
    echo qcbdx -p $project -l $lang $oga
    qcbdx -p $project -l $lang $oga
    cp 01bld/$lang/letter_ids.tab 01bld/$lang/L*.lst $cbdd
}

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
	gx -L01log/gx.log $g -K -k -o $awp -S -D01bld/$a 01bld/$a/$a.sgl
	if [ -s $awp ]; then
#	    xsltproc -o $awp $oscripts/gx-letters.xsl $awp
	    odo_glo_awp $a
	fi
    done
    qpnsplit.sh
    for a in `(cd 01bld ; ls -d qpn-*)`; do
	odo_glo_awp $a
	xsltproc $oscripts/gx-summaries.xsl $awp >01bld/$a/summaries.xml
    done
    gx-html.sh
    odo-glo-web.sh
fi
odo_time ... glossaries end
