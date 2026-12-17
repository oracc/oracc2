#include <oraccsys.h>
#include <mesg.h>
#include <tree.h>
#include <joxer.h>
#include <rnvif.h>
#include <rnvxml.h>
#include <xml.h>
#include <gvl.h>
#include <lng.h>
#include <xmd.h>
#include <atf.h>
#include <gdllib.h>
#include <ag.h>
#include <inl.h>
#include <l3props.h>
#include "ax.h"
#include "ax_reader.h"

const char *error_fn = NULL;
const char *ax_log_fn = NULL;

struct atf_files atf_files;

extern int xmd_ignore_missing;

List *atf_install_lst;

char *tlxfile, *trafile, *xtffile;
int val_flag = 0;

Mloc xo_loc;
FILE *f_xml, *ok_no_ok_fp, *ok_no_no_fp;
const char *file;
int atf_install = 0;
int force = 0;
int links_standalone = 0, links_wordrefs = 1;
int ok_no_files = 0;
const char *project = NULL;
int status;
int rnvtrace;
int verbose;
int xml_to_stdout = 0;

int odt_serial = 0;

static Run *rp;
const char *inputs_from_file = NULL;

extern int agflextrace , agtrace;

int bootstrap_mode = 0;
int exit_status = 0;
int lem_autolem = 0;
int memuse_mode = 0;
int fuzzy_aliasing = 0;
int harvest_notices, lem_dynalem = 0, lem_forms_raw = 0, lem_props_yes = 0,
  lem_props_strict = 0, line_is_unit = 0, named_ents = 0, perform_dsa = 0,
  warn_unlemmatized = 0;

FILE *f_log, *f_unlemm;
int ag = 1;
int cdli_mode = 0;
int check_mode = 1;
int lem_mode = 0;
int trace_mode = 0;
int xcl_output = 0;
int xml_output = 0;

extern struct catinfo *ax_check (const char *str,size_t len);
static void ax_label_xmlid(List *lp);

void
ax_input_term(void)
{
  atf_term();
  xmd_term();
  mesg_print(stderr);
  mesg_term();
  inl_term();
}

void
ax_input(char *atf, size_t len)
{
  static char P[8];
  xmd_ignore_missing = 1;
  mesg_init();
  form_init();
  nl_init();
  gdllib_init();
  ngramify_init();
  inl_init(0);

  char *amp = atf;
  if (verbose)
    {
      fprintf(stderr, "&line\t");
      currmem(stderr);
      fprintf(stderr, "\t%s\t%ld\t%ld\t", rip->fname, rip->line1, len);
      while ('\n' != *atf && '\r' != *atf)
	fputc(*atf++, stderr);
      fputc('\n', stderr);
    }

  Tree *tp = ag_read_atf(amp, len+2);

  if (!atfp)
    return;
  else if (!tp)
    return;
  
  if (!atfp->project)
    {
      mesg_verr(tp->root->mloc, "no #project in %s. Skipping ATF for this text.\n", atfp->pqx);
      ax_input_term();
      return;
    }
  else
    strcpy(P, atfp->pqx);

  proj_init(rp, (ccp)atfp->project);
  XCL *xp = NULL;
  List *ap = NULL;
  const char **apcc = NULL;
  if (tp)
    {
      if (lem_mode)
	{
	  xp = ax_xcl(rp, tp->root->kids);
	  xp->line_is_unit = line_is_unit;
	  tree_curr(tp->root->kids);
	  Node *np = tree_add(tp, NS_XCL, "xcl", tp->root->kids->depth, tp->root->kids->mloc);
	  np->user = xp;
	  np->utype = N_U_XCL;
	  ax_lem(rp, xp);
	  if (xcl_output)
	    {
	      ap = xcl_jox_xcl_ratts(xp);
	      apcc = (const char **)list2array(ap);
	      int i;
	      for (i = 0; i < list_len(ap); i+=2)
		atf_xprop(np, apcc[i], apcc[i+1]);
	    }
	}

      if (!check_mode)
	{
	  if (xml_output)
	    {
	      ax_jox(tp);
	      if (list_len(atfmp->label_xmlid))
		ax_label_xmlid(atfmp->label_xmlid);
	    }
	  else
	    ax_atf(atfmp->atf);
	}

      if (xp)
	{
	  xcl_destroy(&xp);
	  list_free(ap, NULL);
	  free((char*)apcc);
	}

      if (ok_no_files)
	fprintf(status ? ok_no_no_fp : ok_no_ok_fp, "%s\n", atf_files.atf);
      
      if (status)
	{
	  exit_status = status;
	  status = 0;
	}
      ax_input_term();
      tp = NULL; /* abt is tree_term()ed in atf_term */
      if (memuse_mode)
	{
	  fprintf(stderr, "%s processing complete\n", P);
	  currmem(stderr);
	}
    }
}

void
ax_install(char *atf, size_t len)
{
  if ((atf_files.atf_fp = fopen(atf_files.atf, "w")))
    {
      if (len != fwrite(atf, 1, len, atf_files.atf_fp))
	perror(atf_files.atf);
      fclose(atf_files.atf_fp);
    }
}

static void
ax_label_xmlid(List *lp)
{
  FILE *fp = xfopen(atf_files.tlx, "w");
  if (fp)
    {
      Keva *lxp;
      for (lxp = list_first(lp); lxp; lxp = list_next(lp))
	fprintf(fp, "%s\t%s\n", lxp->k, lxp->v);
    }
  xfclose(atf_files.tlx, fp);
}

/* This is where major components like GVL/SLL and lemmatizer sig sets
   get unloaded after all files have been processed. */
static void
ax_full_term(void)
{
  gvl_wrapup();
  /*sll_term_t(sll_sl);*/
  sig_context_term();
  utf2wcs(NULL,NULL);
  wcs2utf(NULL, 0);
  ngramify_term();
  nl_term();
  form_term();
  props_run_term();
  run_term(rp);
  xcl_final_term();
  lnstr_term();
  rnvval_term();
  gdllib_term();
#if 0
#if defined(__APPLE__) && defined(__MACH__)
  fprintf(stderr, "phys: after ax_full_term: %llu\n", currbytes());
#endif
#endif
}

static char * const*
ax_atf_files(void)
{
  static glob_t gres;
  if (!glob_pattern("00atf/*.atf",&gres))
    return gres.gl_pathv;
  else
    return NULL;
}

int
main(int argc, char * const*argv)
{
  extern int agdebug, ag_flex_debug; /* yydebug in gdl.y */
  char *xpd_n = NULL;

  f_log = stderr;
  gdl_flex_debug = gdldebug = 0;
  options(argc, argv, "ACDce::fgGiI:lL::mp:rstuvx");

  if (ax_log_fn)
    {
      FILE *x = fopen(ax_log_fn, "w");
      if (x)
	{
	  fclose(x);
	  f_log = freopen(ax_log_fn, "w", stderr);
	}
      else
	{
	  fprintf(stderr, "ax: unable to write log file %s\n", ax_log_fn);
	  exit(1);
	}
    }
  
  if (!project)
    {
      char *xpd_00lib_n(void);
      project = xpd_n = xpd_00lib_n();
      /*fprintf(stderr, "xpd_00lib_n = %s\n", xpd_n);*/
    }

  if (error_fn)
    {
      if (!(stderr = freopen(error_fn, "w", stderr)))
	{
	  perror(error_fn);
	  exit(1);
	}
    }

  /* -l sets xcl_output and xml_output so this ensures that -cl doesn't do output */
  if (check_mode)
    xml_output = xcl_output = 0;

  if (cdli_mode)
    {
      gdl_CDLI();
      system_project = "cdli";
      gvl_sans_report = 1;
    }
  
  if (ok_no_files)
    {
      ok_no_ok_fp = xfopen("ax.ok", "w");
      ok_no_no_fp = xfopen("ax.no", "w");
      if (!ok_no_ok_fp || !ok_no_no_fp)
	exit(1);
    }

  inl_set_ns(NS_HTM);

  ag_flex_debug = agflextrace = agtrace = agdebug = trace_mode;

  if (trace_mode > 1)
    agflextrace = agtrace = agdebug = 1;

  rp = run_init();
  gdlxml_setup();
  gvl_setup("osl", "osl","020");
  nodeh_register(treexml_o_handlers, NS_XTF, treexml_o_generic);
  nodeh_register(treexml_c_handlers, NS_XTF, treexml_c_generic);
  lang_init();
  lnstr_init();
  
  /* lang_switch uses memo_auto so for the global_lang we clone it into persistent mem */
  struct lang_context *x = lang_switch(NULL,"sux",NULL,NULL,0);
  global_lang = calloc(1, sizeof(struct lang_context));
  *global_lang = *x;

  char * const*files = NULL;
  if (argv[optind])
    files = argv+optind;
  else
    files = ax_atf_files();

  ax_read(project, axr_list, (void*)files);

  if (atf_install)
    {
      FILE *fp = fopen("01bld/lists/atfinstall.lst", "w");
      if (fp)
	{
	  char *s;
	  for (s = list_first(atf_install_lst); s; s = list_next(atf_install_lst))
	    fprintf(fp, "%s\n", s);
	  fclose(fp);
	  list_free(atf_install_lst, free);
	}
      else
	fputs("ax: unable to save 01bld/lists/atfinstall.lst\n", fp);
    }
  
  ax_full_term();
  free(global_lang);

  if (ok_no_files)
    {
      xfclose("ax.ok", ok_no_ok_fp);
      xfclose("ax.no", ok_no_no_fp);
    }
}

int
opts(int opt, const char *arg)
{
  switch (opt)
    {
    case 'A':
      ++amp_trace;
      break;
    case 'c':
      check_mode = 1;
      break;
    case 'C':
      cdli_mode = 1;
      break;
    case 'D':
      /* future use with morph analyzer */
      break;
    case 'e':
      error_fn = arg ? arg : "ax.err";
      break;
    case 'f':
      force = 1;
      break;
    case 'g':
      ok_no_files = 1;
      break;
    case 'G':
      ag = 1;
      break;
    case 'i':
      atf_install = 1;
      atf_install_lst = list_create(LIST_SINGLE);
      break;
    case 'I':
      inputs_from_file = arg;
      break;
#if 0
    case 'L':
      line_trace = 1;
      break;
#endif
    case 'L':
      ax_log_fn = arg ? arg : "ax.log";
      break;
    case 'l':
      if (lem_mode++)
	{
	  l3verbose = 1; /* say -ll to get lem tracing */
	  extern int sigsets_debug;
	  if (lem_mode++ >= 2)
	    sigsets_debug = 1;
	}
      check_mode = 0;
      lem_mode = xcl_output = xml_output = 1;
      break;
    case 'm':
      memuse_mode = 1;
      break;
    case 'p':
      project = arg;
      break;
    case 'r':
      gvl_sans_report = 1;
      break;
    case 's':
      xml_to_stdout = 1;
      break;
    case 't':
      ++trace_mode;
      break;
    case 'u':
      ++line_is_unit;
      break;
    case 'V':
      val_flag = 1;
      break;
    case 'v':
      currmem_brief = 1;
      ++verbose;
      if (verbose > 1)
	{
	  extern int l3verbose;
	  l3verbose = 1;
	}
      break;
    case 'x':
      check_mode = 0;
      xml_output = 1;
      break;
    default:
      return 1;
      break;
    }
  return 0;
}

void
help(void)
{
  fprintf(stderr, "ax: read input from stdin; use -c to check only\n");
}
