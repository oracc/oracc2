include ../../../oracc-am-rules.txt

bin_PROGRAMS=xsltx

scriptdata_DATA=p4-htmlview.xsl p4-corpusview-lib.xsl \
	p4-gdl-HTML.xsl p4-gdl-render-g.xsl \
	p4-xtf-HTML.xsl p4-html-standard.xsl p4-html-util.xsl

noinst_SCRIPTS=wrapper-links.sh

AM_CPPFLAGS+=-I/usr/include/libxml2

xsltx_SOURCES = xsltx.c progtab.c
xsltx_LDADD = $(xLDADD) -lxml2 -lxslt -lexslt
xsltx_DEPENDENCIES = $(xLDADD)

install-exec-hook:
	/bin/bash wrapper-links.sh
