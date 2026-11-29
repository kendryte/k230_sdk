#include "../../src/vicap/src/isp/sdk/t_frameworks/t_common_c/include/common_base.h"

#undef TUNE_EDITION_OPTION_DRIVER_UNITS

// Disable tracer for unit tests - prevents assertion failures when tracer is not initialized
#define REPORT(ret) do { int _ret = (ret); (void)_ret; } while(0)
#define REPORT_IGNORE(ret) do { int _ret = (ret); (void)_ret; } while(0)
#define REPORT_QUIET(ret) do { int _ret = (ret); (void)_ret; } while(0)
#define REPORT_ERRNO(ret) do { int _ret = (ret); (void)_ret; } while(0)
#define LOG_ERROR(format, ...) do { } while(0)
#define LOG_ERROR2(format, ...) do { } while(0)

#include "../../src/vicap/src/isp/sdk/t_frameworks/t_common_c/source/common_memory_stream.c"
