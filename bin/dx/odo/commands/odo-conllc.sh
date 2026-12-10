#!/bin/sh
. ${ORACC}/bin/odo-func.sh
odo_odo $0 $*
for a in `cut -d@ -f1 02pub/atf-data.tab | pqxpand xtf`; do
    conllo=`/bin/echo -n $a | sed 's/xtf$/conllc/'`
    echo vx -Oc $a >$conllo
    vx -Oc $a >$conllo
done
