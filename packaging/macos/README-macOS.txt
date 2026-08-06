allpassphase pro 2.0.3 — macOS installation

Install
=======

1. Open “Install allpassphase.pkg”.
2. Follow the macOS Installer steps. Administrator permission is required because the plug-ins are installed for all users.
3. Rescan Audio Units and VST3 plug-ins in your DAW.

The installer places:

  /Library/Audio/Plug-Ins/Components/allpassphase.component
  /Library/Audio/Plug-Ins/VST3/allpassphase.vst3

Uninstall
=========

Open “Uninstall allpassphase.pkg”. It removes only the allpassphase AU and VST3 bundles. User presets and other plug-ins are not removed.

Security note
=============

The plug-in bundles are ad-hoc signed for direct testing and are not notarized with Apple Developer ID. If macOS shows a Gatekeeper warning on first launch, approve the plug-in in System Settings > Privacy & Security, then rescan it in the host.

The package files themselves are not Developer ID signed. A SHA-256 checksum file is provided next to the DMG in the release downloads when needed.
