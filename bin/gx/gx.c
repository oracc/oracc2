#include <oraccsys.h>
#include <c2types.h>
#include <iome.h>
#include <pool.h>
#include <roco.h>
#include <tree.h>
#include <lng.h>
#include <gdllib.h>
#include <gdlparse.h>
#include <gdlx.h>
#include <gt.h>
#include <cbd.h>
#include <xnn.h>
#include <ns-cbd.h>
#include <cbdyacc.h>
#include <rnvif.h>
#include <rnvxml.h>
#include <joxer.h>
#include <kis.h>
#include "gx.h"

int bootstrap_mode, cmp_mode = 0, lem_autolem, lem_dynalem;
static int major_version = 1, minor_version = 0;
int parse_return = 0;  
extern FILE *bases_fp;
static const char *bases_file;
static const char *dotforms_file = NULL;
const char *output_dir = NULL;
static const char *project = NULL;
static const char *prog = "gx";
static const char *usage_string = "[OPTIONS] [-I input-type] [-O output-type] -i <FILE|-> -o <FILE|->";

const char *out_dir = NULL, *merge_glo = NULL, *parent_glo = NULL, *entry_lines_fn = NULL;

const char *gfn = NULL, *jfn = NULL, *xfn = NULL;
const char *gx_log_fn = NULL;
const char *kis_file = "02pub/l.tpc";

extern int cbd_flex_debug;

int cbd_with_all = 0, glo_output = 0, jsn_output = 0, xml_output = 1;

const char *log_file;
FILE *log_fp;

#ifdef __APPLE__
int cbddebug;
#else
extern int cbddebug;
#endif

static const char *default_input_method = "tg1";

extern Iome *iomethod(const char *str, size_t len);
static Iome *input_method, *output_method;
static Iome_io  input_io, output_io;
const char *input_file, *output_file;

Pool *cbd_pool = NULL;
Tree *cbd_tree = NULL;

/* Different error mechanisms in libraries need to be unified */
const char *errmsg_fn = NULL;
const char *efile = NULL;

/* Hash *cbds = NULL; */ /* defined in nss/cbd/cbdyacc.c */

int check = 1;
int keys = 0;
int trace_mode = 0;
int rnvtrace = 0;
int keepgoing = 0;
int input_validation = 0;
int lnum = 0;
int math_mode = 0;
int output_validation = 1;
int parser_status = 0;
int sigs = 0;
int status = 0;
int stdin_input = 0;
int stdin_output = 0;
int summaries = 0;
int verbose = 0;

const char *file = NULL;
FILE *f_log, *f_xml;
int no_pi = 0;
int do_cuneify = 0;
int use_unicode = 1;
int with_textid = 0;

struct cbd* curr_cbd;
struct entry*curr_entry;

extern int parser_status;

extern int cbdparse(void);
extern void cbdrestart(FILE*);

extern int math_mode;
extern int cbd(const char *fname);
extern int flex(const char *fname);

static void gx_init(void);
static void gx_term(void);
static void io_init(void);

static void
gx_init(void)
{
  f_log = stderr;
  math_mode = no_pi = do_cuneify = use_unicode = 1;
  common_init();
  cbd_pool = pool_init();
  tree_init();
  mesg_init();

  Hash *htokens = hash_create(1024);
  Memo *mtokens = memo_init(sizeof(Gt), 1024);
  lng_init();
  gt_init();
  tcurr = gt_get_tree();
  /*gdl_unicode = 1;*/
  gdllib_init();
  gsort_init();
  gt_config(htokens, mtokens);
  gt_load_oids("sl");
  gvl_setup("osl","osl","020");
  curr_lang_ctxt = global_lang = lang_switch(NULL,"sux",NULL,NULL,0);
  pref_init();
  cbds = hash_create(1);
  with_textid = 0;
}

static Cbd *
gx_cbd_load(const char *fn)
{
  FILE *fp;
  if (!(fp = cbd_l_init(fn)))
    exit(1);

  curr_cbd = cbd_bld_cbd();

  if (dotforms_file)
    if (cbd_df_load(dotforms_file))
      exit(1);
  
  curr_cbd->file = fn;
  phase = "syn";
  parse_return = cbdparse();
  cbd_l_term(fn, fp);
  if (parse_return || parser_status || mesg_status())
    {
      mesg_print(stderr);
      return NULL;
    }
  else
    return curr_cbd;
}

static int
gx_cmp(const char *fn_a, const char *fn_b)
{
  if (fn_a && fn_b)
    {
      Cbd *cpa = gx_cbd_load(fn_a);
      Cbd *cpb = gx_cbd_load(fn_b);
      if (cpa && cpb)
	return cbd_cmp(cpa, cpb);
    }
  else
    fprintf(stderr, "gx: must give two .glo to compare with -C option\n");
  return 1;
}

static void
gx_term(void)
{
  lng_term();
  gdlparse_term();
  mesg_term();
  pool_term(cbd_pool);
  /*tree_term(cbd_tree);*/
  common_term();
  /*treemem_term();*/
}

static void
io_init(void)
{
  if (!input_method)
    input_method = iomethod(default_input_method, strlen(default_input_method));

  if (!check && !output_method)
    output_method = iomethod(default_input_method, strlen(default_input_method));

  if (output_method)
    {
      input_validation = 0;
      output_validation = 1;
    }
  else
    {
      input_validation = 1;
      output_validation = 0;
    }
  
  memset(&input_io, '\0', sizeof(Iome_io ));
  memset(&output_io, '\0', sizeof(Iome_io ));

  if (!input_file)
    input_file = "-";
  if (!check && !output_file)
    output_file = "-";

  file = input_io.fn = input_file;
  if (!efile)
    efile = errmsg_fn = input_file;
  if (!strcmp(input_file, "-"))
    input_io.use_stdio = 1;

  if (output_file)
    {
      output_io.fn = output_file;
      if (!strcmp(output_file, "-"))
	output_io.use_stdio = 1;
    }
}

static void
io_run(void)
{  
  switch (input_method->type)
    {
    case iome_cbd:
      if (!(input_io.fp = cbd_l_init(input_io.fn)))
	exit(1);

      curr_cbd = cbd_bld_cbd();

      if (dotforms_file)
	if (cbd_df_load(dotforms_file))
	  exit(1);
  
      curr_cbd->file = input_io.fn;
      phase = "syn";
      parse_return = cbdparse();
      cbd_l_term(input_io.fn, input_io.fp);

      /*rnvtgi_term();*/

      if (parse_return || parser_status || mesg_status())
	{
	  mesg_print(stderr);
	  if (!keepgoing)
	    {
	      fprintf(stderr, "gx: exiting after syntax errors\n");
	      exit(1);
	    }
	  else
	    mesg_init();
	}

      cbd_psus();

      if (check)
	{
	  validator(curr_cbd);
	  mesg_print(stderr);
	}

      Kis *k = NULL;
      if (keys)
	{
	  k = kis_load(kis_file);
	  if (log_fp)
	    {
	      const char **kk = hash_keys(k->hdata);
	      int i;
	      for (i = 0; kk[i]; ++i)
		fprintf(log_fp, "%s\n", kk[i]);
	    }
	}

      cbd_kis(curr_cbd, k);

      break;
    default:
      fprintf(stderr, "gx: %s input not supported\n", input_method->name);
      exit(1);
      break;
    }

  /* THIS IS WHERE ACTIONS WILL BE EXECUTED */

  if (output_method)
    {
      switch (output_method->type)
	{
	case iome_cbd:
	  /*identity(curr_cbd);*/
	  fprintf(stderr, "gx: tg1 output request should use tg2\n");
	  exit(1);
	  break;
	case iome_x11:
	case iome_x12:
	case iome_x21:
	case iome_x22:
	default:
	  fprintf(stderr, "gx: %s output not supported\n", output_method->name);
	  break;
	}
    }
}

void
gx_output(void)
{
  gt_codes();

  if (out_dir)
    {
      o_jox_sa();
      int l;
      for (l = 0; l < curr_cbd->nletters; ++l)
	{
#define xep curr_cbd->letters[l].entries[e]
	  int e;
	  for (e = 0; xep; ++e)
	    {
	      char fn[strlen(out_dir)+strlen(xep->oid)+5];
	      sprintf(fn, "%s/%s.enx", out_dir, xep->oid); 
	      FILE *efp = xfopen(fn, "w");
	      if (efp)
		{
		  rnvif_init();
		  jox_xml_output(efp);
		  joxer_init(&cbd_data, "cbd", 1, efp, NULL);
		  o_jox_entry_sa(xep);
		  joxer_term(efp,NULL);
		}
	    }
	}
#undef xep
    }
  else
    {
      if (xml_output || jsn_output)
	{
	  if (!jfn)
	    jfn = "cbd.jsn";
	  if (!xfn)
	    xfn = "cbd.xml";

	  FILE *jfp = jsn_output ? fopen(jfn, "w") : NULL;

	  FILE *xfp = xml_output ? ('-' == *xfn ? stdout : fopen(xfn, "w")) : NULL;

	  rnvif_init();
	  if (xml_output)
	    {
	      jox_xml_output(xfp);
	      joxer_init(&cbd_data, "cbd", 1, xfp, NULL);
	      o_jox(curr_cbd);
	      joxer_term(xfp,NULL);
	    }

	  if (jsn_output)
	    {
	      jox_jsn_output(jfp);
	      joxer_init(&cbd_data, "cbd", 0, NULL, jfp);
	      o_jsn(curr_cbd);
	      joxer_term(xfp,NULL);
	    }
	}
      else if (glo_output)
	{
	  if (!gfn)
	    gfn = "cbd.glo";
	  if ('-' != *gfn)
	    {
	      FILE *gfp = freopen(gfn, "w", stdout);
	      if (!gfp)
		{
		  fprintf(stderr, "gx: freopen %s as stdout failed. Stop.\n", gfn);
		  exit(1);
		}
	    }
	  o_glo(curr_cbd);
	}
    }

  if (summaries)
    gx_summaries(curr_cbd);
}

/* To use this simply run 'grep -n @entry 00src/sux.glo >entry_lines.txt' and
   then gx -E entry_lines.txt */
static void
set_entry_lines(void)
{
  unsigned char *mem;
  size_t n;
  int i;
  unsigned char **ll = loadfile_lines3((uccp)entry_lines_fn, &n, &mem);
  Hash *e = hash_create(4196);
  for (i = 0; i < n; ++i)
    {
      unsigned char *num = ll[i];
      unsigned char *cgp = (ucp)strchr((ccp)ll[i], ':');
      *cgp++ = '\0';
      while (!isspace(*cgp))
	++cgp;
      while (isspace(*cgp))
	++cgp;
      hash_add(e, cgp, num);
    }
  cbd_set_entry_lines(e);
}

int
main(int argc, char **argv)
{
  extern void cbdset_debug(int);
  extern int gdl_flex_debug, gdldebug;
  program_values(prog, major_version, minor_version, usage_string, NULL);
  status = 0;
  options(argc,argv,"A:I:O:b:D:dE:e:f:G:gi:o:CchjJKk::l::L::m:P:p:RrsStTwxXv");

  if (gx_log_fn)
    {
      FILE *x = fopen(gx_log_fn, "w");
      if (x)
	{
	  fclose(x);
	  (void)freopen(gx_log_fn, "a", stderr);
	}
      else
	{
	  fprintf(stderr, "gx: unable to write log file %s\n", gx_log_fn);
	  exit(1);
	}
    }

  gdl_flex_debug = gdldebug = cbd_flex_debug = cbddebug = trace_mode;
  /*gdl_word_mode = 1;*/
  gdl_no_xml_ids = 1;
  
  cbdset_debug(trace_mode);

  lng_init();
  mesg_init();
  mesg_uniq_init();
  
  gx_init();
  if (entry_lines_fn)
    set_entry_lines();
  
  if (status)
    {
      fprintf(stderr, "gx: quitting after errors in option processing\n");
      exit(1);
    }

  if (cmp_mode)
    {
      int ret = gx_cmp(argv[optind], argv[optind+1]);
      gx_term();
      exit(ret);
    }

  if (out_dir)
    if (xmkdirs(out_dir))
      {
	fprintf(stderr, "gx: error making dirs for out_dir=%s. Stop\n", out_dir);
	exit(1);
      }

  if (log_file)
    {
      log_fp = xfopen(log_file, "w");
      if (log_fp)
	cbd_log(log_fp);
      else
	exit(1);
    }

  if (bases_file)
    {
      if (!(bases_fp = xfopen(bases_file, "w")))
	exit(1);
    }
  
  if (argv[optind] && !input_file)
    input_file = argv[optind];
  
  io_init();

  if (!input_method)
    input_method = iomethod("cbd", 3);

  io_run();

  if (1)
    gx_output();

  if (dotforms_file)
    {
      List *lp = cbd_df_unused();
      if (list_len(lp))
	{
	  Cform *cp;
	  for (cp = list_first(lp); cp; cp = list_next(lp))
	    mesg_verr(NULL, "%s:%d: %s not found in glossary", cp->f.file, cp->f.lnum, cp->f.sig);
	}
      /*cbd_df_free();*/
    }

  mesg_print(stderr);
  mesg_uniq_term();
  lng_term();
  gx_term();
}

void help(void)
{
  fprintf(stderr, "OPTIONS:\n\n");
  fprintf(stderr, "\t-c\tcheck input and exit without creating output\n");
  fprintf(stderr, "\t-d\tdebug mode\n");
  fprintf(stderr, "\t-e\tset file name to use in errors\n");
  fprintf(stderr, "\t-k\tkeep going despite errors\n");
  fprintf(stderr, "\t-t\ttrace tokenizing\n");
  fprintf(stderr, "\t-T\ttrace TGI validation\n");
  fprintf(stderr, "\t-v\tverbose mode\n");
  fprintf(stderr, "\n\t-A [ACTIONS]\n\n");
  fprintf(stderr, "ACTIONS:\n\n");
  fprintf(stderr, "\t(none yet)\n\n");
  exit(0);
}
int opts(int och, const char *oarg)
{
  switch (och)
    {
    case 'I':
      if (!(input_method = iomethod(oarg, strlen(oarg))))
	{
	  fprintf(stderr, "gx: unknown input method: %s\n", oarg);
	  status = 1;
	}
      break;
    case 'O':
#if 1
      out_dir = oarg;
#else
      if (!(output_method = iomethod(oarg, strlen(oarg))))
	{
	  fprintf(stderr, "gx: unknown output method: %s\n", oarg);
	  status = 1;
	}
#endif
      break;
    case 'a':
      break;
    case 'b':
      bases_file = oarg;
      break;
    case 'C':
      cmp_mode = 1;
      break;
    case 'c':
      check = 1;
      xml_output = jsn_output = 0;
      break;
    case 'D':
      output_dir = oarg;
      break;
    case 'd':
      cbddebug = 1; /* = tg2debug */
      break;
    case 'E':
      entry_lines_fn = oarg;
      break;
    case 'e':
      efile = errmsg_fn = oarg;
      break;
    case 'f':
      dotforms_file = oarg;
      break;
    case 'G':
      glo_output = 1;
      gfn = oarg;
      jsn_output = xml_output = 0;
      break;
    case 'g':
      glo_output = 1;
      break;
    case 'h':
      usage();
      break;
    case 'i':
      input_file = oarg;
      break;
    case 'J':
      xml_output = 0;
    case 'j':
      jsn_output = 1;
      break;
    case 'K':
      keepgoing = 1;
      break;
    case 'k':
      keys = 1;
      if (oarg)
	kis_file = oarg;
      break;
    case 'L':
      gx_log_fn = oarg ? oarg : "gx.log";
      break;
    case 'l':
      if (oarg)
	log_file = oarg;
      else
	log_file = "gx-kis.log";
      break;
    case 'm':
      merge_glo = oarg;
      break;
    case 'n':
      break;
    case 'o':
      xfn = output_file = oarg;
      break;
    case 'P':
      parent_glo = oarg;
      break;
    case 'p':
      project = oarg;
      break;
    case 'R':
      dupform_reverse = 1;
      break;
    case 'r':
      rnvtrace = 1;
      break;
    case 's':
      sigs = 1;
      break;
    case 'S':
      summaries = 1;
      break;
    case 't':
      trace_mode = 1;
      break;
    case 'T':
      rnvtrace = 1;
      break;
    case 'v':
      verbose = 1;
      break;
    case 'w':
      cbd_with_all = 1;
      break;
    case 'X':
      jsn_output = 0;
    case 'x':
      xml_output = 1;
      break;
    default:
      return 1;
    }
  return 0;
}

#if 0
void
cbd_rnc_init(void)
{
  if (xml_output)
    {
#if 0      
      extern int cbdrnc_len;
      char *cbd = cbdrnc();
      rnc_start = rnl_s("ORACC_SCHEMA/cbd.rnc",cbd,cbdrnc_len);
      status = !rnc_start;
#endif
    }
  else if (output_method)
    {
      char fn[12];
      sprintf(fn, "%s.rnc", output_method->name);
      if (!xaccess(fn, R_OK, 0))
	{
	  fprintf(stderr, "gx: found output method schema %s\n", fn);
	  rnc_start = rnl_fn(fn);
	  status = !rnc_start;
	}
      else
	{
	  fprintf(stderr, "gx: no such output method schema %s\n", fn);
	}
    }
}
#endif
