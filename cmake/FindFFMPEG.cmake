# [local-build patch] FindFFMPEG for builds without vcpkg.
# Honors FFMPEG_ROOT (e.g. a BtbN "win64-gpl-shared" distribution with
# include/, lib/ and bin/). Sets the variables consumed by
# Core/GameEngineDevice/CMakeLists.txt:
#   FFMPEG_FOUND, FFMPEG_INCLUDE_DIRS, FFMPEG_LIBRARY_DIRS, FFMPEG_LIBRARIES

if(NOT FFMPEG_ROOT)
	set(FFMPEG_ROOT "" CACHE PATH "FFmpeg SDK root (contains include/ and lib/)")
endif()

find_path(FFMPEG_INCLUDE_DIR
	NAMES libavcodec/avcodec.h
	PATHS "${FFMPEG_ROOT}/include" "${FFMPEG_ROOT}"
	NO_DEFAULT_PATH
)
if(NOT FFMPEG_INCLUDE_DIR)
	find_path(FFMPEG_INCLUDE_DIR NAMES libavcodec/avcodec.h)
endif()

set(_FFMPEG_COMPONENTS avcodec avformat avutil swscale swresample)
set(FFMPEG_LIBRARIES "")
foreach(_comp ${_FFMPEG_COMPONENTS})
	find_library(FFMPEG_${_comp}_LIBRARY
		NAMES ${_comp}
		PATHS "${FFMPEG_ROOT}/lib" "${FFMPEG_ROOT}/lib64"
		NO_DEFAULT_PATH
	)
	if(NOT FFMPEG_${_comp}_LIBRARY)
		find_library(FFMPEG_${_comp}_LIBRARY NAMES ${_comp})
	endif()
	if(FFMPEG_${_comp}_LIBRARY)
		list(APPEND FFMPEG_LIBRARIES ${FFMPEG_${_comp}_LIBRARY})
	endif()
endforeach()

get_filename_component(FFMPEG_LIBRARY_DIRS "${FFMPEG_avcodec_LIBRARY}" DIRECTORY)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(FFMPEG
	REQUIRED_VARS
		FFMPEG_INCLUDE_DIR
		FFMPEG_avcodec_LIBRARY
		FFMPEG_avformat_LIBRARY
		FFMPEG_avutil_LIBRARY
		FFMPEG_swscale_LIBRARY
)

if(FFMPEG_FOUND)
	set(FFMPEG_INCLUDE_DIRS "${FFMPEG_INCLUDE_DIR}")
	mark_as_advanced(FFMPEG_INCLUDE_DIR FFMPEG_LIBRARY_DIRS FFMPEG_LIBRARIES)
endif()
