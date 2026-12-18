%define api.prefix {cbd}
%file-prefix "cbd"
%locations
%define parse.error verbose
%{
#include <stdio.h>
#include <stdarg.h>
#include "form.h"
#include "cbd.h"
#include "mesg.h"

#define CBDLTYPE_IS_DECLARED 1
#define CBDLTYPE Mloc

#define yylineno cbdlineno

static Cform *curr_form;
static struct meta *curr_meta;
struct sense *curr_sense;
static struct pleiades *curr_pleiades;

int base_comma;

extern int parser_status;
extern int yydebug;

extern int bang, star;
extern int yylex(void);
#define dup(s) npool_copy((unsigned char *)(s),curr_cbd->pool)
%}
%union { char *text; int i; }

%token	ENDOF  0
%token  <text> 		CF
%token  <text> 		CGP_N
%token  <text> 		GW
%token  <text> 		LANGSPEC
%token  <text> 		POS
%token  <text> 		TEXTSPEC
%token  <text> 		WORDSPEC
%token  <text> 		PROJSPEC
%token	<text>		OIDSPEC
%token  <text> 		FILESPEC
%token  <text> 		URLSPEC
%token	<text>		DCF
%token	<text>		SENSE
%token	<text>		NEWSENSE
%token	<text>		SENSEL
%token	<text>		NEWSENSEL
%token	<text>		LANG
%token	<text>		BASE_PRI
%token	<text>		BASE_ALT
%token	<text>		BASE_END
%token	<text>		BASE_ERR
%token  <text> 		FFORM
%token  <text> 		FLANG
%token  <text> 		FRWS
%token  <text> 		FBASE
%token  <text> 		FSTEM
%token  <text> 		FCONT
%token  <text> 		FMORPH
%token  <text> 		FMORPH2
%token  <text> 		FNORM
%token	<text> 		PL_ID
%token	<text> 		PL_UID
%token	<text>		PL_COORD
%token	<text>		PL_ALIAS
%token	<i>		BIB
%token	<i>		OID
%token	<i>		COLLO
%token	<i>		PROP
%token	<i>		NOTE
%token	<i>		INOTE
%token	<i>		ISSLP
%token	<i>		EQUIV

%token ENTRY END_ENTRY SENSES END_SENSES PROJECT NAME PROPS RELDEF
       ALIAS BASES FORM END_FORM MERGE PARTS RENAME WHY ALLOW PHON ROOT
       STEM EDISC SDISC EDISCL SDISCL EOL CBD TRANSLANG GWL I18N
       NOTEL BFF BASE_PRC BASE_ALO BASE_ALM BASE_ALC

%token <text> '%'
%token <text> '#'
%token <text> '.'
%token <text> '['

%start cbd

%%

cbd: 		header entrylist { cbd_wrapup(); return(parser_status); }
	|      	header  	 { return(parser_status); }
	|	/* empty */ 	 { return(parser_status); }
	;

header:		reqheader
	|	reqheader optheader
	;

reqheader: 	atproject atlang atname
	;

optheader:	optheader_one
	|	optheader_multi
	|	optheader_one optheader_multi
	|	optheader_multi optheader_one
	;

optheader_one: 	atcbd
	|	attranslang
	|	ati18n
	|	atcbd attranslang
	|	atcbd ati18n
	|	attranslang atcbd
	|	attranslang ati18n
	|	ati18n atcbd
	|	ati18n attranslang
	|	atcbd attranslang ati18n
	|	atcbd ati18n attranslang
	|	attranslang atcbd ati18n
	|	attranslang ati18n atcbd
	|	ati18n atcbd attranslang
	|	ati18n attranslang atcbd
	;
		
optheader_multi:
		atprops
	|	atreldef
	|	optheader_multi atprops
	|	optheader_multi atreldef
	;

atproject: PROJECT WORDSPEC { curr_cbd->project = (ucp)yylval.text; }

atlang:    LANG    WORDSPEC { curr_cbd->lang = (ucp)yylval.text; }

atname:    NAME    TEXTSPEC { curr_cbd->name = (ucp)yylval.text; }

atcbd:	   CBD     WORDSPEC { curr_cbd->version = (ucp)yylval.text; }

atprops:	PROPS WORDSPEC { cbd_bld_props(curr_cbd, yylval.text); }

atreldef:	RELDEF TEXTSPEC { cbd_bld_reldef(curr_cbd, yylval.text); }

attranslang:	TRANSLANG WORDSPEC { curr_cbd->trans = (ucp)yylval.text; }

ati18n:		I18N TEXTSPEC	  { curr_cbd->i18nstr = yylval.text; }
		
cgplist: cgp
	 | cgplist cgp

cgp:    	CGP_N { cgp_n(); }
	|	CF '[' GW ']' POS { cgp_save((ucp)$1, (ucp)$3, (ucp)$5); } ;
	|	CF '[' GW ']' EOL { lyyerror(@1, "expected POS but found end of line"); }
	|	CF '[' GW EOL { lyyerror(@1, "missing ']' (and maybe POS) after GW"); }
	|	CF ']' POS { lyyerror(@1, "missing '[' before GW"); }
	;

disc:	disc_df
	|	disc_df disc_trs
	;

disc_df:	EDISC TEXTSPEC /* | FILESPEC | URLSPEC */ { curr_entry->disc = cbd_bld_tag(@1, curr_entry, "disc", (ucp)$2); }
	|     	SDISC TEXTSPEC { curr_sense->disc = cbd_bld_tag(@1, curr_entry, "disc",(ucp)$2); }
	;

disc_trs:	disc_tr
	|	disc_trs disc_tr
	;
		
disc_tr:	EDISCL LANGSPEC TEXTSPEC /* | FILESPEC | URLSPEC */ { cbd_bld_discl(@1, curr_entry, (ccp)$2, (ucp)$3, 0); }
        |     	SDISCL LANGSPEC TEXTSPEC 			    { cbd_bld_discl(@1, curr_entry, (ccp)$2, (ucp)$3, 1); }

entrylist:	entry
	|	entrylist entry

entry: 		entry_block end_entry
	|	entry_block lang_block end_entry 
	|	entry_block lang_block senses_block end_entry 
	|	entry_block lang_block senses_block meta end_entry 
	|	entry_block senses_block end_entry
	|	entry_block senses_block meta end_entry
	|	entry_block meta end_entry
	|	entry_block entry_block end_entry { lyyerror(@2,"duplicate @entry or missing @end entry"); }
	|	entry_block senses_block lang_block end_entry  { lyyerror(@3, "lang block fields must come before senses block"); }
	|	entry_block ENDOF 		  { lyyerror(@2,"input ended without @end entry"); return(1); }
	;

entry_block:    atentry
	|	atentry entryrels
	| 	atentry entryrels partses
	| 	atentry entryrels partses disc
	|	atentry modentry
	|	atentry modentry entryrels
	| 	atentry modentry entryrels partses
	| 	atentry modentry entryrels partses disc
	|	atentry modentry partses
	| 	atentry partses
	| 	atentry partses disc
	| 	atentry disc
	;

atentry: 	ent_cgp		     { cbd_bld_entry_cgp(curr_entry); }
        |	'+' ent_cgp 	     { cbd_bld_entry_cgp(curr_entry); 
    				       cbd_bld_edit_entry(curr_entry, '+'); } ;
	|	'-' ent_cgp  why     {
	    			      cbd_bld_entry_cgp(curr_entry);
    				      cbd_bld_edit_entry(curr_entry, '-');
				      cbd_bld_edit_why(curr_entry, yylval.text); } ;
	;

ent_cgp: 	begin_entry cgp
	|	begin_entry cgp gwls
	;

gwls:		gwl
	|	gwls gwl
	;

gwl:		GWL LANGSPEC TEXTSPEC { cbd_bld_gwl(@1,curr_entry,(ccp)$2,(ucp)$3); }
	;

begin_entry:  	entry_wrapper { curr_entry = cbd_bld_entry(@1,curr_cbd); 
	                        curr_meta = curr_entry->meta = cbd_bld_meta_create(curr_entry); } ;

entry_wrapper:	 ENTRY
	;

why:		WHY TEXTSPEC

modentry: 	RENAME cgp { cbd_bld_edit_entry(curr_entry, '>'); } ;
	| 	MERGE  cgp { cbd_bld_edit_entry(curr_entry, '|'); } ;

entryrels:	entryrel
	|	entryrels entryrel
	;

entryrel:	alias
	|	bff
	;

alias:  	atalias cgp 	{ cbd_bld_alias(@1,curr_entry); }
	|	DCF TEXTSPEC 	{ cbd_bld_dcf(@1,curr_entry, (ucp)$1, (ucp)$2); }
	;

atalias:	ALIAS

bff:  		atbff TEXTSPEC
	;

atbff:	BFF

partses:	parts
	| 	partses parts
	;

parts:  	atparts cgplist { curr_parts->cgps = cgp_get_all(); }

atparts: 	PARTS { curr_parts = cbd_bld_parts(@1,curr_entry); }

end_entry:	END_ENTRY { cbd_end_entry(@1); }
	|	error END_ENTRY { mesg_print(stderr); mesg_init();
    				  /* fprintf(stderr, "skipping to next @end entry\n"); */
				  yyclearin; yyerrok; }
		;

lang_block: bases_block
	| 	bases_block forms
	| 	forms
		;

bases_block: allows
	|	allows bases_fields
	|	bases_fields
		;

bases_fields: 	phon
	|	phon root
	|	phon root stems
	|	phon root stems bases
	|	root
	|	root stems
	|	root stems bases
	|	stems
	|	stems bases
	|	bases
		;

allows:	     	allow
	| 	allows allow
		;

allow: 	     ALLOW WORDSPEC '=' WORDSPEC { cbd_bld_allow(@1,curr_entry,(ucp)$2,(ucp)$4); } 

bases:	     atbases baselist

atbases:     BASES
		
baselist:    	base
	| 	baselist base
		;

base: 	     	base_pris
	| 	base_pris BASE_ALO base_alts
	| 	base_pris BASE_ALO base_alts BASE_ALC
		;

base_pris:	base_pri
	|	base_pris BASE_PRC base_pri
	;

base_alts:	base_alt
	|	base_alts BASE_ALM base_alt
	;

base_pri:	BASE_PRI 	  { cbd_bld_bases_pri(@1, curr_entry, NULL, (ucp)$1); }
	|	LANGSPEC BASE_PRI { cbd_bld_bases_pri(@1, curr_entry, (ucp)$1, (ucp)$2); }
	|	BASE_END          { cbd_bld_bases_pri(@1, curr_entry, NULL, (ucp)"\n"); }
	;

base_alt:	BASE_ALT  { cbd_bld_bases_alt(@1, curr_entry, (ucp)$1); }
	|	BASE_END  { cbd_bld_bases_alt(@1, curr_entry, (ucp)"\n"); }
	;

phon:		PHON TEXTSPEC { curr_entry->phon = cbd_bld_tag(@1, curr_entry, "phon", (ucp)$2); }

root:		ROOT TEXTSPEC { curr_entry->root = cbd_bld_tag(@1, curr_entry, "root", (ucp)$2); }

stems:	atstem stemlist

stemlist: stem
	|	stemlist stem

stem:		TEXTSPEC { cbd_bld_stem(@1, curr_entry, (ucp)$1); }

atstem: 	STEM
								
forms:		form
	|	forms form

form:		atform formlang end_form

atform:		FORM		{ curr_form = cbd_bld_form(@1, curr_entry); }

end_form:	END_FORM	{ cbd_bld_form_setup(curr_entry, curr_form); curr_form = NULL; }

formlang:	fform
	|	fform flang
	|	fform flang frws
	|	fform frws
	| 	fform form_args
	|	fform flang form_args
	|	fform flang frws form_args
	|	fform frws form_args
	;

fform:	     	FFORM 		{ curr_form->f.form = (ucp)$1; }
flang: 		FLANG 		{ curr_form->f.lang = (ucp)$1; }
frws: 		FRWS 		{ curr_form->f.rws  = (ucp)$1; }

form_args:
          form_arg
	| form_args form_arg
	;

form_arg:
	  fbase
	| fcont
	| fstem
	| fmorph
	| fmorph2
	| fnorm
	;

fbase: 		FBASE 		{ curr_form->f.base = (ucp)$1; }
fstem: 		FSTEM 		{ curr_form->f.stem = (ucp)$1; }
fcont: 		FCONT 		{ curr_form->f.cont = (ucp)$1; }
fmorph:        	FMORPH  	{ curr_form->f.morph = (ucp)$1; }
fmorph2: 	FMORPH2 	{ curr_form->f.morph2 = (ucp)$1; }
fnorm: 		FNORM 		{ curr_form->f.norm = (ucp)$1; }

senses_block: senses
	      | begin_senses sensesmeta end_senses

begin_senses: SENSES		{ curr_entry->begin_senses = cbd_bld_locator(@1); curr_meta = NULL; }
end_senses:   END_SENSES	{ curr_meta = curr_entry->meta; curr_entry->end_senses = cbd_bld_locator(@1); }
		
senses:	      sense
	      | senses sense
	      ;

sense:	      senseline
	      | senseline disc
	      | senseline modsense
	      | senseline modsense disc

sensesmeta:   sensemeta
	      | sensesmeta sensemeta

sensemeta:    senseline
	      | senseline disc
	      | senseline meta
	      | senseline modsense
	      | senseline modsense disc
	      | senseline modsense disc meta
	      | senseline disc meta

senseline:	senseline_en
	|	senseline_en senseline_trs
	|	NEWSENSE
	|	NEWSENSEL
		;
		
senseline_en:	atsense pos mng
	|	atsense sid pos mng
	|	atsense sid sok pos mng
	|	atsense sid sok sgw pos mng
	|	atsense sid sgw pos mng
	|	atsense sok pos mng
	|	atsense sok sgw pos mng
	|	atsense sgw pos mng
	;

senseline_trs:	senseline_tr
	|     	senseline_trs senseline_tr
	;

senseline_tr:	atsensel slang pos mng
	|	atsensel slang sid pos mng
	|	atsensel slang sid sok pos mng
	|	atsensel slang sid sok sgw pos mng
	|	atsensel slang sid sgw pos mng
	|	atsensel slang sok pos mng
	|	atsensel slang sok sgw pos mng
	|	atsensel slang sgw pos mng
	;

atsense:      	ssense
	|	'+' ssense	{ (void)cbd_bld_edit_sense(curr_entry, '+'); }
	|	'-' ssense	{ (void)cbd_bld_edit_sense(curr_entry, '-'); }

atsensel:      	SENSEL 		{ curr_sense = cbd_bld_sensel(@1, curr_entry); }
		;

ssense:		SENSE 		{ curr_sense = cbd_bld_sense(@1, curr_entry);
		    		  if (curr_entry->begin_senses) {
				      curr_meta = curr_sense->meta = cbd_bld_meta_create(curr_entry); } }
		;

slang:		'%'    	{ curr_sense->lng = (ucp)$1; }

sid:		'#' 	{ curr_sense->sid = (ccp)$1; }
sok:		'.' 	{ curr_sense->num = (ucp)$1; }
sgw:		'['  	{ curr_sense->sgw = (ucp)$1; }
pos:		POS /* should be restricted to legal POS */	  { curr_sense->pos = (ucp)$1; }
mng:		TEXTSPEC /* shouldrestrict to disallow [ and ] */ { curr_sense->mng = (ucp)$1;
  								    cbd_end_sense(); }
		
modsense: 	RENAME POS TEXTSPEC { curr_sense = cbd_bld_edit_sense(curr_entry, '>');
    				      curr_sense->pos = (ucp)$2;
			              curr_sense->mng = (ucp)$3; }
           | 	MERGE  POS TEXTSPEC { curr_sense = cbd_bld_edit_sense(curr_entry, '|'); 
    				      curr_sense->pos = (ucp)$2;
			              curr_sense->mng = (ucp)$3; }

meta:	anymeta
	|	meta anymeta

anymeta: 	pleiades
	| 	prop
	| 	oid
	| 	collo
	| 	equiv
	| 	bib
        | 	inote
        | 	isslp
        | 	notes
		/*  REL GOES HERE */

equiv: 		EQUIV TEXTSPEC			{ lyyerror(@1, "@equiv has no %LANG"); }
	|	EQUIV LANG TEXTSPEC		{ cbd_bld_meta_add(@1,curr_entry, curr_meta, $1, "equiv",
		    					   cbd_bld_equiv(curr_entry,(ucp)$2,(ucp)$3)); }
		;

isslp:		ISSLP TEXTSPEC			{ cbd_bld_meta_add(@1, curr_entry, curr_meta, $1, "isslp", (ucp)$2); }

bib:		BIB TEXTSPEC			{ cbd_bld_meta_add(@1,curr_entry, curr_meta, $1, "bib", (ucp)$2); }

inote:		INOTE TEXTSPEC			{ cbd_bld_meta_add(@1,curr_entry, curr_meta, $1, "inote", (ucp)$2); }

notes:		note
	|	note notels

notels: 	notel
	|	notels notel

note:		NOTE TEXTSPEC			{ cbd_bld_note(@1, curr_entry, curr_meta, (ucp)$2); }
notel:		NOTEL LANGSPEC TEXTSPEC	       	{ cbd_bld_notel(@1, curr_entry, curr_meta, (ccp)$2, (ucp)$3); }

pleiades:	pl_id pl_coord
	|	pl_id pl_coord pl_aliases
pl_id:		PL_ID TEXTSPEC			{ curr_pleiades = cbd_bld_pl_id(@1,curr_entry,(ucp)$2); }
pl_coord:	PL_COORD TEXTSPEC		{ cbd_bld_pl_coord(@1,curr_pleiades,(ucp)$2); }
pl_aliases: 	pl_alias
	|	pl_aliases pl_alias
pl_alias:	PL_ALIAS TEXTSPEC		{ cbd_bld_pl_alias(@1,curr_pleiades,NULL,(ucp)$2); }
	|	PL_ALIAS LANGSPEC TEXTSPEC     	{ cbd_bld_pl_alias(@1,curr_pleiades,(ccp)$2,(ucp)$3); } /* not in scanner.l yet */

prop:		PROP TEXTSPEC			{ cbd_bld_meta_add(@1,curr_entry, curr_meta, $1, "prop", (ucp)$2); }
oid:		OID OIDSPEC			{ cbd_bld_meta_add(@1,curr_entry, curr_meta, $1, "oid", (ucp)$2); }
collo:		COLLO TEXTSPEC			{ cbd_bld_meta_add(@1,curr_entry, curr_meta, $1, "collo", (ucp)$2); }

%%

void
yyerror(const char *s)
{
  YYLTYPE loc;
  extern const char *file;
  extern int yylineno;
  loc.file = (char *)file;
  loc.line = yylineno;
  if (!strncmp(s, "syntax error, ", strlen("syntax error, ")))
    s += strlen("syntax error, ");
  mesg_verr(&loc, "%s\n", s);
  /*fprintf(stderr, "%s\n", s);*/
}

void
lyyerror(YYLTYPE loc, char *s)
{
  mesg_err(&loc, s);
  ++parser_status;
}

void
vyyerror(YYLTYPE loc, char *s, ...)
{
  if (s)
    {
      va_list ap;
      va_start(ap, s);
      mesg_averr(&loc, s, ap);
      va_end(ap);
      ++parser_status;
    }
}
