#ifndef _NASH_CONTAINER_SETTINGS_H
#define _NASH_CONTAINER_SETTINGS_H

const char *cntr_settings_root_get(void);
int cntr_settings_root_set(const char *path);

char *const *cntr_settings_init_get(void);
int cntr_settings_init_set(char *const *argv);

#endif
