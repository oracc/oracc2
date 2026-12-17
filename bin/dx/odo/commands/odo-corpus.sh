#!/bin/dash
. ${ORACC}/bin/odo-func.sh
odo_odo $0 $*

odo-catalog.sh

## These two were in o2-cat but they belong in corpus really
##
## Update: looks like normlinks.tab is no longer used though the json
## build does build a version of it.

### atflinks.plx >01bld/atflinks.tab
### linknorm.plx 01bld/atflinks.tab >01bld/normlinks.tab

### This used to rebuild 01bld/project.sig but that should not be needed
### any more. It also handled batching, but with the odo architecture in
### which .atf are installed first and then xtf conversion is done in
### the individual text directories batching will not be used either.
###
###o2-atf.sh

# This is the new way of updating 02pub/lemm-*.sig
glosigx $proj

# .ods files are handled in lx-atfsources.sh so make sure that is
# always called before atfinstall

set 00atf/*.atf
if [ "$1" != "00atf/*.atf" ]; then
#    atfinstall -p $odo_proj 00atf/*.atf
    odo-atf.sh build $*
    odo-tok.sh
else
    echo $0: no 00atf/*.atf to pass to atfinstall.
fi

odo-glo.sh

# 02www/inst currently holds signlist instances but could hold others in future
#rm -fr 02www/inst

# odo-xtf-extras.sh handles data derived from .xtf; odo-atf.sh creates the xtf
odo-xtf-extras.sh $*

# odo_time indexing begins ...
# qindex.sh $odo_proj
# odo_time ... indexing ends

odo-signlist.sh

#o2-web-corpus.sh
#o2-weblive.sh
odo-web.sh

odo-finish.sh
