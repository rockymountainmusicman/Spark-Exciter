# Spark Exciter
Harmonic exciter, VST3 + Standalone (Windows). Built by GitHub Actions - see the Actions tab.
Controls: Frequency (where the exciting starts), Drive, Character (0% = odd/tube-like-edge, 100% = even/warm),
Amount (how much is added), Output, Listen (hear only the added harmonics),
Original steep filter (the first version's filter, which cuts a hole above Frequency; on by itself in songs saved with that version, so they sound the same).
Alias-suppressed saturation without oversampling, so no latency. Stereo or mono.
Licence note: JUCE is AGPLv3/commercial - see juce.com/juce-8-licence.

## Presets and window
A preset menu (top right of the window) loads factory settings; presets never change the output level. The window is resizable. Mono, stereo and mono-in/stereo-out are supported.

## Installing (Windows, Mac and Linux)

Every push builds all three on GitHub. Open the run under **Actions** and download from its artifacts:

- **SparkExciter-Windows** (from *Build*): run `SparkExciter-Setup.exe`. The VST3 goes to `C:\Program Files\Common Files\VST3\Umberfield Audio`, the app to
  `C:\Program Files\Umberfield Audio`, with a Desktop shortcut if you want one.
  A copy from before the Umberfield Audio folder is removed. The bare VST3 is in the download too.
- **SparkExciter-Mac** (from *Build Mac*): open `SparkExciter-Mac.pkg`, for Intel and Apple Silicon, macOS 11 or later. It installs the VST3, the Audio
  Unit (Logic, GarageBand), and the app in *Applications / Umberfield Audio* with a Desktop shortcut if you want one. It is not signed with an Apple developer account, so the first time macOS
  blocks it: open *System Settings > Privacy & Security* and click *Open Anyway*.
- **SparkExciter-Linux** (from *Build*): unpack `SparkExciter-Linux.tar.gz` and run `./install.sh`. The VST3 goes to `~/.vst3/Umberfield Audio`, the app to
  the applications menu, with a Desktop shortcut if you want one.
  `./install.sh --uninstall` removes it. Built on Ubuntu 24.04 (needs glibc 2.39 or later).
