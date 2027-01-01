#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <oraccsys.h>
#include <oracclocale.h>
#include <tree.h>
#include <xml.h>
#include <xnn.h>
#include <ns-gdl.h>
#include <gdllib.h>
#include <gdlparse.h>
#include <lng.h>
#include <ns-asl.h>
#include <rnvif.h>
#include <rnvxml.h>
#include <gdllib.h>
#include <gdlr.h>
#include <gt.h>
#include <gsort.h>
#include <gvl.h>

/* test harness for gvl/gdl libraries */

GDL *gp = NULL;

static Mloc ml;

Hash *keyhash = NULL;
Pool *keypool = NULL;

Pool *gdlx_pool = NULL;

Mloc xo_loc;
FILE *f_xml;
const char *file;
int deep_mode = 0;
int key = 0;
int verbose = 0;
int status;
int rnvtrace;

extern int gdl_flex_debug, gdldebug, gdlflextrace;

int bare_mode = 0;
int check_mode = 0;
int cuneify_mode = 0;
int gdlseq_mode = 0;
int gdlseq_oid_mode = 0;
#if 0
extern int gdlsig_depth_mode;
#endif
int gt_mode = 0;
int error_stdout = 0;
const char *fname = NULL;
int gdl_c10e_mode = 1;
int gdl_one_off_mode = 0;
int gsort_mode = 0;
const char *gvl_script_type = NULL;
int identity_mode = 0;
int json_mode = 0;
int ns_output = 0;
int pedantic = 0;
const char *project = "osl"; /* use the signlist found in this project */
int rnv_xml = 0;
int signatures = 0;
int trace_mode = 0;
int uname_mode = 0;
int validate = 0;
int wrapper = 0;

FILE *fp;
List *gslp;

static void
test_identity(char *s, Tree *t)
{
  const char *res = NULL;
  if (t->root && t->root->kids)
    {
      if (t->root->kids->text)
	res = t->root->kids->text;
      else if (!strcmp(t->root->kids->name, "g:w"))
	{
	  if (gdl_ascii)
	    res = prop_val(t->root->kids, "atf:form");
	  if (!res)
	    res = prop_val(t->root->kids, "form");
	}
      else
	printf("%s\t(null)\n", s);
    }

  if (res && strcmp(s, res))
    printf("%s\t%s\n", s, res);
}

void
gdlx_gt_init(void)
{
  gsort_init();
  gt_load_oids("sl");
  gt_init();
  gdlparse_init(gt_get_tree()->tm, gp);
}

void
gdlx_gt_term(void)
{
  gdlparse_term();
  gt_term();
}

void
process_one(Tree *tp, char *s)
{
  List *mp = NULL;
  if (cuneify_mode)
    {
      const unsigned char *ucun = (uccp)gvl_cuneify_tree(tp), *ivs;
      if (bare_mode)
	{
	  if (key)
	    printf("\t%s\n", ucun);
	  else
	    printf("%s\t%s\n", s, ucun);
	}
      else
	{
	  if (gvl_script_type)
	    ivs = gvl_ivs(ucun, NULL);
	  else
	    ivs = (uccp)"not done";
	  printf("ucun %s => %s => ivs %s\n", s, ucun, ivs);
	}
    }
  else if (gdlseq_mode)
    {
      unsigned const char *seq = NULL;
      unsigned char s2[strlen(s)+1];
      if (key)
	seq = gdlseq((ucp)s);
      else
	{
	  strcpy((char*)s2,s);
	  seq = gdlseq(s2);
	}
      if (gdlseq_oid_mode)
	seq = sll_oids_of(seq, "_");
      if (key)
	printf("\t%s\n", seq);
      else
	{
	  printf("%s\t%s\n", s, seq);
	}
    }
  else if (uname_mode)
    {
      if (strstr(project, "pcsl"))
	gvl_uname_prefix = "PROTO-CUNEIFORM";
      else
	gvl_uname_prefix = "CUNEIFORM";
      const unsigned char *uname = (uccp)gvl_uname_tree(tp);
      if (key)
	printf("\t%s\n", uname);
      else
	printf("%s\t%s\n", s, uname);
    }
  else
    {
      mp = mesg_retrieve();
      if (mp && list_len(mp))
	{
	  List *tmp = list_create(LIST_SINGLE);
	  unsigned const char *msg = NULL;
	  for (msg = list_first(mp); msg; msg = list_next(mp))
	    if (pedantic || (!strstr((ccp)msg, "qualified") && !strstr((ccp)msg, "unknown")))
	      list_add(tmp, (void*)msg);
	  if (list_len(tmp))
	    {
	      if (error_stdout)
		{
		  mesg_print2(stdout, tmp);
		  fflush(stdout);
		}
	      else
		mesg_print2(stderr, tmp);
	    }
	}

      if (identity_mode)
	test_identity(s, tp);
      else if (gsort_mode)
	{
	  GS_head *ghp;
	  list_add(gslp, (ghp = gsort_prep(tp)));
	  if (verbose)
	    gsort_show(ghp);
	}
      else if (!check_mode)
	{
	  if (signatures)
	    {
	      unsigned const char *sig = gdl_render_sig(tp->root, deep_mode);
	      if (bare_mode)
		fprintf(stdout, "%s\n", sig);
	      else
		fprintf(stdout, "%s\t%s\n", s, sig);
	      fflush(stdout);
	    }
	  else if (ns_output)
	    tree_xml_rnv(stdout, tp, &gdl_data, "gdl");
	  else
	    tree_xml(stdout, tp);
	}
    }
}

void
do_one_gt(char *s)
{
  if (ml.line)
    gdlparse_reset();
  ++ml.line;
  mesg_init();
  Gt *tokp = gt_token(&ml, (ucp)s, 0, NULL);
  gt_xml(stdout, tokp);
}

void
do_one(char *s)
{
  Tree *tp = NULL;

#if 0
  static int saved_deep = -1;
  if (-1 == saved_deep)
    saved_deep = gdlsig_depth_mode;
#endif
  
  if (s[strlen(s)-1] == '\n')
    s[strlen(s)-1] = '\0';
  if (s[strlen(s)-1] == '+')
    {
      s[strlen(s)-1] = '\0';
#if 0
      saved_deep = gdlsig_depth_mode;
      gdlsig_depth_mode = 1;
#endif
    }
  
  if (ml.line)
    gdlparse_reset();
  else
    gdlparse_init(NULL, gp);
  
  ++ml.line;
  mesg_init();
  gdlparse_string(&ml, s);

  tp = tcurr;

  process_one(tp, s);

#if 0
  gdlsig_depth_mode = saved_deep;
#endif
  /*tree_term(tp);*/
}

void
do_many(const char *fn)
{
  if ('-' == *fn)
    {
      fp = stdin;
      fn = "<stdin>";
    }
  else
    fp = fopen(fn, "r");
  if (fp)
    {
      char buf[1024], *s, *orig_s;
      ml.file = fn;
      ml.line = 0;
      if (wrapper)
	printf("<gdlx>");

      if (gt_mode)
	gdlx_gt_init();

      while ((s = fgets(buf, 1024, fp)))
	{
	  if (key)
	    {
	      s[strlen(s)-1] = '\0';
	      if (!gsort_mode)
		printf("%s", s);
	      else
		orig_s = (char*)pool_copy((uccp)s, keypool);
	      int i = 1;
	      while (i < key)
		{
		  while (*s && '\t' != *s)
		    ++s;
		  ++i;
		  if (*s)
		    ++s;
		}
	      if (*s)
		{
		  char *t = s;
		  while (*t && '\t' != *t)
		    ++t;
		  if (*t)
		    *t = '\0';
		}
	      if (gsort_mode)
		hash_add(keyhash, pool_copy((uccp)s, keypool), orig_s);
	    }
	  if (gt_mode)
	    do_one_gt(s);
	  else
	    do_one(s);
	}
      if (wrapper)
	printf("</gdlx>");

      if (gt_mode)
	gdlx_gt_term();
    }
  else
    fprintf(stderr, "gdlx: file %s can't be read\n", fn);
}

/* Initialization and parser preparation sequence is important:
 *
 * options() cannot set gdllib.h #define variables
 *
 * lang initialization must come before gdl_create_tree()
 *
 * gdl_create_tree() must come before setting gdllib.h #defines
 *
 */

int
main(int argc, char **argv)
{
  setlocale(LC_ALL, ORACC_LOCALE);
    
  gdl_flex_debug = gdldebug = 0;
  gp = gdl_GDL();
  options(argc, argv, "abcCdef:gG:ik:lnop:PqQrstTuUvwW");

  gp->gdl_auto_id_ = 1;
  gp->gdlpool_ = pool_init();

  /* This ensures that the options set on the command-line become
     default options for each parse in a do_many */
  *GDL_default_p = *gp;

  gdllib_init();

  if (gt_mode)
    gdlx_gt_init();
  
  gdl_flex_debug = gdldebug = trace_mode;
  if (trace_mode > 1)
    gdlflextrace = 1;

  if (ns_output)
    {
      extern int xml_printing;
      xml_printing = 1;
      rnvxml_init_err();
      rnvif_init();
      rnvxml_init(&asl_data, "gdl");
      gdlxml_rnv_setup();
    }
#if 0
  else if (json_mode)
    gdljsn_setup();
#endif
  else
    gdlxml_setup();

  if (!strcmp(project, "pcsl"))
    gdl_set_lang(NULL, "qpc", NULL);
  else
    gvl_setup(project, project, "020"); /*FIXME*/

  if (gvl_script_type)
    gvl_set_script(gvl_script_type);

  if (gsort_mode)
    {
      keyhash = hash_create(4096);
      keypool = pool_init();
      gsort_init();
      gslp = list_create(LIST_SINGLE);
    }

  if (argv[optind])
    {
      ml.file = "<argv1>";
      ml.line = 0;
      if (gt_mode)
	do_one_gt(argv[optind]);
      else
	do_one(argv[optind]);
    }
  else if (fname)
    do_many(fname);
  else
    do_many("-");

  if (gsort_mode)
    {
      GS_head ** ghp = (GS_head**)list2array(gslp);
      int n = list_len(gslp), i;
      qsort(ghp, n, sizeof(GS_head*), gsort_cmp);
      if (key)
	{
	  for (i = 0; i < n; ++i)
	    fprintf(stdout, "%s\t%s\n", ghp[i]->s, (char*)hash_find(keyhash, ghp[i]->s));
	}
      else
	{
	  for (i = 0; i < n; ++i)
	    fprintf(stdout, "%s\n", ghp[i]->s);
	}
      gsort_term();
    }

  gdllib_term();

  if (gt_mode)
    gdlx_gt_term();
  
  return 0;
}

int
opts(int opt, const char *arg)
{
  switch (opt)
    {
#if 0
    case '1':
      gdl_one_off_mode = 1;
      break;
#endif
    case 'a':
      gp->gdl_ascii_ = 1;
      gp->gdl_unicode_ = 0;
      break;
    case 'b':
      bare_mode = 1;
      break;
    case 'c':
      check_mode = 1;
      break;
    case 'C':
      cuneify_mode = 1;
      break;
    case 'd':
      deep_mode = 1;
      break;
    case 'e':
      error_stdout = 1;
      mesg_prefix(">>");
      gvl_sans_report = 1;
      break;
    case 'f':
      fname = optarg;
      break;
    case 'g':
      gsort_mode = 1;
      break;
    case 'G':
      gvl_script_type = optarg;
      break;
    case 'i':
      identity_mode = 1;
      break;
    case 'j':
      json_mode = 1;
      break;
      /* process the key counting from 1; print the entire line first
	 and append the result of processing */
    case 'k':
      key = atoi(optarg);
      break;
    case 'l':
      gp->gdl_legacy_ = 1;
      break;
    case 'L':
      gp->word_lang_tag_ = optarg;
      break;
    case 'n':
      ns_output = 1;
      break;
    case 'o':
      gdl_orig_mode = 1;
      break;
    case 'p':
      project = arg;
      break;
    case 'P':
      gvl_strict = pedantic = 1;
      break;
    case 'Q':
      gdlseq_oid_mode = 1;
    case 'q':
      gdlseq_mode = 1;
      break;
    case 'r':
      ns_output = rnv_xml = 1;
      break;
    case 's':
      signatures = 1;
      break;
    case 't':
      ++trace_mode;
      break;
    case 'T':
      gt_mode = 1;
      break;
    case 'u': /* uptranslate to canonicalized version */
      gdl_c10e_mode = 1;
      break;
    case 'U':
      uname_mode = 1;
      break;
    case 'v':
      validate = 1;
      break;
    case 'w':
      wrapper = 1;
      break;
    case 'W':
      /* Word mode is now the default and there is no variable */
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
  fprintf(stderr, "gdlx: give grapheme on command line or use -c / -i and read lines from stdin\n");
}
