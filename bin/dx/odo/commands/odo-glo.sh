#!/bin/dash
. ${ORACC}/bin/odo-func.sh
odo_odo $0 $*

project=$odo_proj

grep -v '' 02pub/l.tpc >01tmp/l.sig
rm -f 01tmp/sig-langs
siglangx 01tmp/l.sig | sed 's/qpn-.*$/qpn/' | sort -u >01tmp/sig-langs
echo qpn >01tmp/glo-langs
set 00lib/*.glo
if [ "$1" != "00lib/*.glo" ]; then
    for a in $* ; do
	/bin/echo -n $a | cut -d/ -f2 | cut -d. -f1 >>01tmp/glo-langs
    done
fi
sort -u 01tmp/glo-langs 01tmp/sig-langs | grep -v qpn- >01tmp/odo-glo-langs
for a in `cat 01tmp/odo-glo-langs` ; do mkdir -p 01bld/$a ; done
sigglox -p $odo_proj 01tmp/l.sig
for a in `grep -v qpn- 01tmp/sig-langs` ; do gx -o 01bld/$a/$a.sgx 01bld/$a/$a.sgl ; done
