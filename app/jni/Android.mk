# Use decoder backends that are included in the source archives.
USE_STBIMAGE := true
SUPPORT_AVIF := false
SUPPORT_JPG := false
SUPPORT_JXL := false
SUPPORT_PNG := false
SUPPORT_WEBP := false

SUPPORT_WAV := true
SUPPORT_FLAC_DRFLAC := true
SUPPORT_FLAC_LIBFLAC := false
SUPPORT_VORBIS_STB := true
SUPPORT_VORBIS_LIBVORBIS := false
SUPPORT_VORBIS_LIBTREMOR := false
SUPPORT_MP3_DRMP3 := true
SUPPORT_MP3_MPG123 := false
SUPPORT_WAVPACK := false
SUPPORT_GME := false
SUPPORT_MOD_XMP := false
SUPPORT_MID_TIMIDITY := false
SUPPORT_OPUS := false

include $(call all-subdir-makefiles)
