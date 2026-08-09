# allpassphase pro 2.1.0

This release packages the current allpassphase pro build for direct use on macOS and Windows. The DSP, parameter IDs, preset format, and host automation remain compatible with the previous release.

## Highlights

- Universal 2 macOS builds for both Apple Silicon and Intel Macs.
- AU, VST3, and CLAP formats are included for macOS.
- The macOS DMG contains a selectable installer: users can choose which formats to install.
- A native macOS uninstaller app replaces the old uninstall package. It can remove AU, VST3, and CLAP independently and keeps user presets.
- Windows includes a VST3 installer with a selectable installation folder, plus a manual ZIP archive.
- The DMG is simplified to four items: README, installer package, Copyright folder, and uninstaller app.

## macOS installation

Open the DMG and launch `Install allpassphase.pkg`. Use Customize to select Audio Unit, VST3, and/or CLAP. The installer places plug-ins in the standard system plug-in folders.

To remove the plug-in, open `Uninstall allpassphase.app`, select the formats to remove, and approve the administrator prompt. User presets are not removed.

## Windows installation

Run the `allpassphase-v2.1.0-Windows-x64-Setup.exe` installer and choose the VST3 destination. The default is the shared Windows VST3 folder, but another location can be selected. The VST3 ZIP remains available for manual installation.

## Security and attribution

The macOS plug-in bundles, installer-related app, and packages use ad-hoc signatures and are not notarized with an Apple Developer ID. macOS may require manual approval in Privacy & Security on first launch. This project is an independent fork of [enummusic/allpassphase](https://github.com/enummusic/allpassphase); the original project and included third-party licenses remain credited in the distribution.
