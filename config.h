#ifndef CONFIG_H
#define CONFIG_H

#include "types.h"
#include "utils.h"
#include "logging.h"
#include "resource_control.h"

// Prototipos de funciones de configuración
int read_config_file(const char* filename);

#endif