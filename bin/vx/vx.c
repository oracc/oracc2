#include <oraccsys.h>
#include <lng.h>
#include <gdllib.h>
#include <gdlparse.h>
#include "vx.h"
#include "conll.h"

int blank_lines = 0, conll_lines = 0, s_words = 0, verbose = 0;
Omode conllo_text = 0;
Omode output_mode = 0;
const char *files_fn = NULL, *translation_fn = NULL;
const char *error_fn = NULL, *vxout_fn = NULL;

FILE *conllo_fp;
Pool *vxpool;

static void
vx_one(const char *f)
{
  mesg_init();

  if (OM_CONLLO == output_mode)
    xmlid_h = hash_create(1024);
  vxpool = pool_init();
  Tree *tp = vx_load(f);

  switch (output_mode)
    {
    case OM_CATF:
      vx_catf(tp, stdout);
      break;
    case OM_IDENTITY:
      vx_identity(tp, stdout);
      break;
    case OM_CONLLO:
      vx_conllo(tp, conllo_fp);
      hash_free(xmlid_h, NULL);
      break;
    default:
      fprintf(stderr, "vx: no output method for output_mode = %d\n", output_mode);
      break;
    }

  mesg_print(stderr);
  mesg_term();
  tcurr = tp;
  gdlparse_term();  
  gdl_render_str(NULL, NULL, NULL);
  pool_term(vxpool);
  vxpool = NULL;
}

int
main(int argc, char *const *argv)
{
  gdl_flex_debug = gdldebug = 0;
  setlocale(LC_ALL, ORACC_LOCALE);
  mesg_init();
  lng_init();
  struct lang_context *x = lang_switch(NULL,"sux",NULL,NULL,0);
  global_lang = calloc(1, sizeof(struct lang_context));
  *global_lang = *x;
  options(argc, argv, "bcCe::f:IloOt:vx::");

  if (error_fn)
    {
      if (!(stderr = freopen(error_fn, "w", stderr)))
	{
	  perror(error_fn);
	  exit(1);
	}
    }

  if (vxout_fn)
    {
      if (!(stdout = freopen(vxout_fn, "w", stdout)))
	{
	  perror(vxout_fn);
	  exit(1);
	}
    }
  
  if (conllo_text == OM_CATF || output_mode == OM_CATF)
    {
      vx_catf_init();
      gdl_CDLI();
    }
  else
    vx_oatf_init();

  if (!output_mode)
    output_mode = OM_IDENTITY;

  /* Pre-load setup */
  switch (output_mode)
    {
    case OM_CONLLO:
      vx_attr_p = vx_attr_xmlid;
      vx_epsd_init();
      conllo_fp = stdout;
      conll_dump_global(conllo_fp);
      break;
    default:
      ;
    }

  vx_xtf_init();

  if (argv[optind])
    {
      if (access(argv[optind], R_OK))
	{
	  if (strchr(argv[optind], ':'))
	    {
	      char *fn = expand(NULL, argv[optind], "xtf");
	      if (!access(fn, R_OK))
		vx_one(fn);
	      else
		fprintf(stderr, "vx: no such file %s\n", fn);
	    }
	  else
	    {
	      fprintf(stderr, "vx: no such file %s\n", argv[optind]);
	      exit(1);
	    }
	}
      else
	vx_one(argv[optind]);
    }
  else
    {
#define _MAX_LINE 2048
      char *line, linebuf[_MAX_LINE];
      FILE *files_fp;
      if (files_fn)
	{
	  if (!(files_fp = fopen(files_fn, "r")))
	    {
	      perror(files_fn);
	      exit(1);
	    }	  
	}
      else
	files_fp = stdin;
      while ((line = fgets(linebuf,_MAX_LINE,files_fp)))
	{
	  if (line[strlen(line)-1] == '\n' || feof(files_fp))
	    {
	      if ('\n' == line[strlen(line)-1])
		line[strlen(line)-1] = '\0';
	      if (strchr(line, ':'))
		{
		  char *at = strchr(line, '@');
		  if (at)
		    *at = '\0';
		  char *fn = expand(NULL,line,"xtf");
		  if (!access(fn, R_OK))
		    {
		      if (verbose)
			{
			  fputs("mem: ", stderr);
			  currmem(stderr);
			  fprintf(stderr, "\t%s\n", line);
			}
		      vx_one(fn);
		    }
		}
	      else
		fprintf(stderr,"vx requires qualified IDs, ignoring %s\n", line);
	    }
	  else
	    {
	      fprintf(stderr,"vx: qualified ID input line too long\n");
	      exit(1);
	    }
	}
    }

  gdllib_term();
  gvl_wrapup();
  
  if (conllo_text == OM_CATF || output_mode == OM_CATF)
    vx_catf_term();

  if (OM_CONLLO == output_mode)
    vx_epsd_term();

  vx_xtf_term();
  utf2wcs(NULL,0);
  wcs2utf(NULL,0);

  lmemo_term();
  free(global_lang);
  
#if HASH_DEBUG
  hash_end_debug();
#endif
}

int
opts(int opt, const char *arg)
{
  switch (opt)
    {
    case 'b':
      blank_lines = 1;
      break;
    case 'c':
      conllo_text = OM_CATF;
      break;
    case 'C':
      output_mode = OM_CATF;
      break;
    case 'e':
      error_fn = arg ? arg : "vx.err";
      break;
    case 'f':
      files_fn = arg;
      break;
    case 'l':
      conll_lines = 1;
      break;
    case 'o':
      conllo_text = OM_OATF;
      break;
    case 'O':
      output_mode = OM_CONLLO;
      break;
    case 'I':
      output_mode = OM_IDENTITY;
      break;
    case 't':
      translation_fn = arg;
      break;
    case 'v':
      currmem_brief = 1;
      ++verbose;
      break;
    case 'x':
      vxout_fn = arg ? arg : "vx.conll";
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
  fprintf(stderr, "vx -[MODE] [FILE]\n");
}
