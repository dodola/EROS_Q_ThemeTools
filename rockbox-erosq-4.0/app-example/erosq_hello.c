#include "plugin.h"

enum plugin_status plugin_start(const void *parameter)
{
    (void)parameter;
    rb->splash(2 * HZ, "Hello EROS Q");
    return PLUGIN_OK;
}
