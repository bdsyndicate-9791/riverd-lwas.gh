#ifndef LOGGING_H
#define LOGGING_H

#include "types.h"

// Variables para logging
extern int g_logging_enabled;
extern char g_log_file_path[MAX_PATH_LENGTH];
extern int g_log_level;  // 0: debug, 1: info, 2: warn, 3: error

// Prototipos de funciones de logging
void init_logging();
void write_log(int level, const char *format, ...);

#endif