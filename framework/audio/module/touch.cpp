#include <foo/func/classregistry.h>

#ifdef MODULE_MOD
MACRO_TOUCH_CLASS(CMODFormat)
#endif

#ifdef MODULE_MTM
MACRO_TOUCH_CLASS(CMTMFormat)
#endif

#ifdef MODULE_S3M
MACRO_TOUCH_CLASS(CS3MFormat)
#endif

//#ifdef MODULE_XM
//MACRO_TOUCH_CLASS(CXMFormat)
//#endif
