# CouchLight

Called AlphaTV until version 3.9. Updating keeps everything you have set up.

A TV player for Android TV, Fire TV and Android phones (Android 6 or later). Install [`CouchLight.apk`](CouchLight.apk). Installed apps offer new versions by themselves.

For Windows 10 and 11 (64-bit) there is [`CouchLight-Setup-4.1.2.exe`](windows/CouchLight-Setup-4.1.2.exe). It isn't signed, so Windows may ask first: choose **More info**, then **Run anyway**.

CouchLight comes with no channels, movies or series, and isn't connected to any TV service. You add your own sources: an Xtream login, an M3U link or an M3U file. Only add sources you have the right to watch.

## Open-source software

- AndroidX Media3, Guava, Kotlin: Apache License 2.0
- FFmpeg 6.1.1: GNU LGPL 2.1. The app loads it as a separate library, `libalphaaudio.so`. The source is unmodified and available from [ffmpeg.org](https://ffmpeg.org/releases/ffmpeg-6.1.1.tar.xz). Our wrapper, build script and the license text are in `ffmpeg-decoder/`.
- Windows version: libVLC by VideoLAN (LGPL 2.1 or later, a few parts GPL 2; source at [videolan.org](https://download.videolan.org/pub/videolan/vlc/)), OpenJDK by Eclipse Temurin (GPL 2 with Classpath Exception; source at [adoptium.net](https://adoptium.net)), JNA, SQLite JDBC, Gson, ZXing, kXML and TwelveMonkeys ImageIO. All of it is unmodified, and the license texts are in the `licenses` folder where CouchLight is installed.
