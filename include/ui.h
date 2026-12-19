#ifndef WATER_QUALITY_UI_H
#define WATER_QUALITY_UI_H

#include "record.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Run the interactive menu until the user exits or input reaches EOF. */
void ui_run_menu(WaterSampleStore *store, const char *data_path,
                 const char *report_path);

#ifdef __cplusplus
}
#endif

#endif
