#include "public/hv_dev_map.h"
#ifdef HV_DEV_MAP_CAPACITY
#error dev mapping must be absent without the explicit build flag
#endif
int main(void) { return 0; }
