include ../../oracc-am-rules.txt

bin_PROGRAMS=ax atfdatax atfinstall atfsigs

bin_SCRIPTS=atfmake.sh atftoks.sh atfsb.sh atfsb-one.sh

data_DATA=Makefile.atf

ax_SOURCES=ax.c ax_atf.c ax_run.c ax_prj.c ax_xcl.c ax_lem.c ax_jox.c axjoxfnc.c \
	ax_files.c ax_reader.c ax_project.c
ax_LDADD = $(xLDADD) $(top_srcdir)/lib/atfgdl/libatfgdl.la 
ax_DEPENDENCIES = $(ax_LDADD)

atfdatax_SOURCES=atfdata.c atfdata.lex.c atfidentity.lex.c atf_cdli.c
atfdatax_LDADD = $(xLDADD)
atfdatax_DEPENDENCIES = $(atfdatax_xLDADD)

atfdata.lex.c: atfdata.l

atfidentity.lex.c: atfidentity.l

atfinstall_SOURCES=atfinstall.c
atfinstall_LDADD = $(xLDADD)
atfinstall_DEPENDENCIES = $(atfinstall_xLDADD)

atfsigs_SOURCES=atfsigs.c
atfsigs_LDADD = $(xLDADD)
atfsigs_DEPENDENCIES = $(atfsigs_xLDADD)

