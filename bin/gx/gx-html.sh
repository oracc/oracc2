#!/bin/sh
. ${ORACC}/bin/odo-func.sh
odo_time HTML glossaries ...

set +x
webcbd=01bld/www/cbd
set 01bld/*/articles-with-periods.xml
if [ "$*" != "01bld/*/articles-with-periods.xml" ]; then
    proj=`oraccopt`
    params="--stringparam oracc ${ORACC} --stringparam config-xml 02xml/config.xml --stringparam project $proj"
    scripts=${ORACC}/lib/scripts
    for a in $* ; do
	l=`/bin/echo $a | cut -d/ -f2`
	d=$webcbd/$l
	sub="--stringparam subdir $l"
	awp=01bld/$l/articles-with-periods.xml
	if [ -s $awp ]; then
	    rm -fr $d
	    mkdir -p $d
	    xsltproc $params -o $d/toc.html $scripts/gxh-summaries-HTML.xsl 01bld/$l/summaries.xml
	    xsltproc $params -o $d/summaries.html $scripts/gxh-overview-HTML.xsl 01bld/$l/summaries.xml
	    xsltproc $params -o $d/articles.html $scripts/gxh-articles-HTML.xsl $awp
	    xsltproc $params $sub $scripts/gxh-split-html.xsl $d/articles.html
	    xsltproc $params -o $d/onebigfile.html $scripts/gxh-cbd-OBF-HTML.xsl $d/articles.html
	    xsltproc $params $sub -o $d/toc-obf.html $scripts/gxh-chunk-html.xsl $d/onebigfile.html
	    xsltproc $params -o $d/toc-cbd.html $scripts/gxh-toc-cbd.xsl $d/toc.html
	    xsltproc $params -o 01bld/$l/subpage-form.xml $scripts/gxh-forms-HTML.xsl $awp
	    xsltproc $params $sub $scripts/gxh-split-html.xsl 01bld/$l/subpage-form.xml
	    xsltproc $params -o 01bld/$l/subpage-norm.xml $scripts/gxh-norms-HTML.xsl $awp
	    xsltproc $params $sub $scripts/gxh-split-html.xsl 01bld/$l/subpage-norm.xml
	    xsltproc $params -o 01bld/$l/subpage-morph.xml $scripts/gxh-morphs-HTML.xsl $awp
	    xsltproc $params $sub $scripts/gxh-split-html.xsl 01bld/$l/subpage-morph.xml
	    xsltproc -o $d/$l.map $ORACC/lib/scripts/gx-sig-map.xsl 01bld/$l/articles-with-periods.xml
	else
	    echo $0: skipping empty $awp
	fi
    done
fi
