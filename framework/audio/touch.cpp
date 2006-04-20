#include <foo/func/classregistry.h>

#ifdef AUDIO_USE_PORTAUDIO
MACRO_TOUCH_CLASS(CAudioKit_PortAudio)
#endif

#ifdef AUDIO_USE_RTAUDIO
MACRO_TOUCH_CLASS(CAudioKit_RtAudio)
#endif
