# Contains options for VCPKG features

option(RTS_BUILD_OPTION_FFMPEG "Enable FFmpeg support" OFF)
if(RTS_BUILD_OPTION_FFMPEG)
    list(APPEND VCPKG_MANIFEST_FEATURES "ffmpeg")
endif()

option(RTS_BUILD_OPTION_OPENAL "Enable OpenAL audio support" OFF) # [local-build patch] x64 audio via OpenAL Soft (PR #784 port)

# Windows games load the OS icu.dll at runtime. Only the unit tests link ICU from vcpkg.
if(RTS_BUILD_OPTION_TESTS)
    list(APPEND VCPKG_MANIFEST_FEATURES "tests")
endif()

option(RTS_BUILD_OPTION_PROFILE_TRACY "Build code with Tracy profiling enabled." OFF)
if(RTS_BUILD_OPTION_PROFILE_TRACY)
    list(APPEND VCPKG_MANIFEST_FEATURES "tracy")
endif()
