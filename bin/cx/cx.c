#include <oraccsys.h>
#include "cx.h"

const char *arg_project;
const char *cx_log_fn = NULL;
int merge_fields = 0;
int remap_only = 0;
int sortinfo_only = 0;
int uniq_only = 0;
int verbose = 0;


Cx *
cx_init(void)
{
  mesg_init();
  Cx *cp = calloc(1, sizeof(Cx));
  cp->project = arg_project;
  cp->msort = memo_init(sizeof(Fsort), 1024);
  cx_roco(cp);
  cp->p = pool_init();
  cp->cfg = xpd_init(cp->project, cp->p);
  return cp;
}

int
cx_load(Cx *c, const char *cat)
{
  if (!access(cat, R_OK))
    {
      /* All catalogues must have fields in row one */
      if ((c->rr[0] = roco_load(cat, 1, "-", NULL, NULL, NULL)))
	{
	  c->rr[0]->user = c;
	  int rt = cx_roco_id_index(c->rr[0]);
	  if (rt == 0)
	    return 0;
	  else if (rt > 0)
	    {
	      roco_reorder(c->rr[0], 0, rt);
	      return 0;
	    }
	  else
	    {
	      fprintf(stderr, "cx: no id_text, id_composite, or o:id in row 0\n");
	      return 1;
	    }
	}
      else
	return 1;
    }
  else
    {
      fprintf(stderr, "cx: unable to read catalogue `%s'\n", cat);
      return 1;
    }
}

/* In oracc build context cx is invoked as
 *
 *   cx -b 01bld/00cat/outer-[pqx].tsv 01bld/00cat/local-[pqx].tsv 01bld/00cat/extra-[pqx].tsv 
 *
 * Otherwise cx expects a single catalogue as its input.
 */

int
main(int argc, char * const *argv)
{
  options(argc, argv, "bL::mp:rsvt:u");
  if (!arg_project && !uniq_only)
    {
      fprintf(stderr, "cx: must give project with -p [PROJECT]. Stop.\n");
      return 1;
    }

  if (cx_log_fn)
    {
      FILE *x = fopen(cx_log_fn, "w");
      if (x)
	{
	  fclose(x);
	  (void)freopen(cx_log_fn, "w", stderr);
	}
      else
	{
	  fprintf(stderr, "cx: unable to write log file %s\n", cx_log_fn);
	  exit(1);
	}
    }
  
  if (uniq_only)
    return cx_uniq(argv[optind]);

  ff_verbose = verbose;
  Cx *c = cx_init();
  if (cx_load(c, argv[optind]))
    {
      fprintf(stderr, "cx: error loading catalogue. Stop.\n");
      return 1;
    }
  else
    {
      roco_field_indexes(c->rr[0]);
      cx_keydata(c);
      if (remap_only)
	return cx_remap(c);
      else
	{
	  const char *cmp = xpd_option(c->cfg, "cat-merge-periods");
	  if (merge_fields || (cmp && !strcmp(cmp, "yes")))
	    cx_merge_periods(c->rr[0]);
	  c->sirr[0] = cx_si_marshall(c->rr[0]);
	  cx_sortinfo(c);
	  if (!sortinfo_only)
	    {
	      struct cx_xml_user xu = { c , c->sirr[0] };
	      c->rr[0]->user = &xu;
	      fprintf(stdout, "<xmd-set project=\"%s\">", c->project);
	      fprintf(stdout, "<xmd-set source=\"%s\">", c->rr[0]->file);
	      roco_write_xml(stdout, c->rr[0]);
	      fputs("<?destfile #close?>\n", stdout);
	      fputs("</xmd-set>", stdout);
	      fputs("</xmd-set>", stdout);
	    }
	}
    }
  mesg_print(stderr);
}

int
opts(int opt, const char *arg)
{
  switch (opt)
    {
    case 'L':
      cx_log_fn = arg ? arg : "cx.log";      
      break;
    case 'm':
      merge_fields = 1;
    case 'p':
      arg_project = arg;
      break;
    case 'r':
      remap_only = 1;
      break;
    case 's':
      sortinfo_only = 1;
      break;
    case 'u':
      uniq_only = 1;
      break;
    case 'v':
      ++verbose;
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
  ;
}
