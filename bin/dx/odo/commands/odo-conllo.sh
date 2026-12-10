#!/bin/sh
. ${ORACC}/bin/odo-func.sh
odo_odo $0 $*
for a in `cut -d@ -f1 02pub/atf-data.tab | pqxpand xtf`; do
    conllo=`basename $a .xtf`.conllo
    vx -Oo $a >$conllo
done
