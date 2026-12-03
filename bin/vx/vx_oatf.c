#include <oraccsys.h>
#include <gdllib.h>
#include "vx.h"

GDLR_config *vx_oatf_config;

void
vx_oatf_init(void)
{
  vx_oatf_config = gdl_render_setup_vx(GDLR_VX_OATF, gdlr_c10e_text);
}
