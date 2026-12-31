#ifndef GDLX_H_
#define GDLX_H_
extern void grx_jox(Node *np, const char *gdltag);
extern void grx_jox(Node *np, const char *gdltag);
extern int grx_jox_gdl(Node *np, Node*gdl);
extern void gdlstate_rawxml(FILE *fp, gdlstate_t sp);
extern void grx_jox_tx_o_wrapper(Node *np, void *user);
extern void grx_jox_tx_c_wrapper(Node *np, void *user);

#endif/*GDLX_H_*/
