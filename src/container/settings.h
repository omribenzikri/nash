#ifndef _NASH_CONTAINER_SETTINGS_H
#define _NASH_CONTAINER_SETTINGS_H

const char *cntr_settings_workspace_get(void);
int cntr_settings_workspace_set(const char *path);

const char **cntr_settings_init_get(void);
int cntr_settings_init_set(const char **argv);

#endif
