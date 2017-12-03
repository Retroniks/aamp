/* Windows */
#if defined F_PLATFORM_WINDOWS
#	include "os/win/pa_win_hostapis.c"
#	include "os/win/pa_win_util.c"
#	include "os/win/pa_win_waveformat.c"
#	include "os/win/pa_win_coinitialize.c"
#	include "os/win/pa_x86_plain_converters.c"

#	if PA_USE_DS
#		include "hostapi/dsound/pa_win_ds.c"
#		include "hostapi/dsound/pa_win_ds_dynlink.c"
#	elif PA_USE_WMME
#		include "hostapi/wmme/pa_win_wmme.c"
#	elif PA_USE_WASAPI
#		include "hostapi/wasapi/pa_win_wasapi.c"
#	elif PA_USE_WDMKS
#		pragma comment(lib, "advapi32.lib")
#		include "hostapi/wdmks/pa_win_wdmks.c"
#	endif
#endif

/* Linux */
#if defined F_PLATFORM_UNIX
#	include "os/unix/pa_unix_hostapis.c"
#	include "os/unix/pa_unix_util.c"

#	if PA_USE_ALSA
#		include "hostapi/alsa/pa_linux_alsa.c"
#	elif PA_USE_OSS
#		include "hostapi/oss/pa_unix_oss.c"
#	endif
#endif

/* OSX */
#if defined F_PLATFORM_OSX
#	include "hostapi/coreaudio/pa_mac_core.c"
#	include "hostapi/coreaudio/pa_mac_core_blocking.c"
#	include "hostapi/coreaudio/pa_mac_core_utilities.c"
#endif
