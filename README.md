# AlphaTV

A TV player for Android TV, Fire TV and Android phones (Android 6 or later). Install [`AlphaTV.apk`](AlphaTV.apk). Installed apps offer new versions by themselves.

AlphaTV comes with no channels, movies or series, and isn't connected to any TV service. You add your own sources: an Xtream login, an M3U link or an M3U file. Only add sources you have the right to watch.

## Open-source software

- AndroidX Media3, Guava, Kotlin: Apache License 2.0
- FFmpeg 6.1.1: GNU LGPL 2.1. The app loads it as a separate library, `libalphaaudio.so`. The source is unmodified and available from [ffmpeg.org](https://ffmpeg.org/releases/ffmpeg-6.1.1.tar.xz). Our wrapper, build script and the license text are in `ffmpeg-decoder/`.
