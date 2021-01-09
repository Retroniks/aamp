#if 0 // Use stb_vorbis
#	define STB_VORBIS_HEADER_ONLY
#	include "stb_vorbis.c"

#	include "miniaudio.c"

#	undef STB_VORBIS_HEADER_ONLY
#	include "stb_vorbis.c"
#else
#	include "miniaudio.h"
#	include "miniaudio_vorbis.h"

#	include "miniaudio.c"

#	define MINIAUDIO_IMPLEMENTATION
#	include "miniaudio_vorbis.h"
#endif