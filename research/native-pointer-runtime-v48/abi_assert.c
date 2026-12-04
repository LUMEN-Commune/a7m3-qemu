#include <stddef.h>
#include "a7native_abi.h"
_Static_assert(sizeof(a7native_paths_v3)==16,"ARM paths ABI drift");
_Static_assert(sizeof(a7native_status_record_v3)==172,"ARM status ABI drift");
_Static_assert(offsetof(a7native_status_record_v3,pinned_self)==76,"pin field offset");
_Static_assert(offsetof(a7native_status_record_v3,ever_published)==120,"publication field offset");
_Static_assert(A7NATIVE_MAGIC_V3==UINT32_C(0x33524e41),"status magic");
_Static_assert(A7NATIVE_VERSION_V3==3,"status version");
int a7_abi_compile_only(void) {return 0;}
