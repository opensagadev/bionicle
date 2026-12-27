// from matohero src/nu2api/nucore/pc/pcapi_stubs.c

int pc_app_active = 1;

/* A PC device flag; with it set, materials with fxid 0x90 also go to the fx item list
 * (name ours). */
int pc_unknown_3513db0;

/* PC render flags; materials only cull with bit 3 set while their cull option is on
 * (name ours). */
int pc_render_flags;

/* Lets the renderer draw while the app is inactive (name ours). */
int pc_render_inactive;
