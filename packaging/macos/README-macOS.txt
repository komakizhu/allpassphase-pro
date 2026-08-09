allpassphase pro 2.1.0 — macOS installation

Install
=======

1. Open “Install allpassphase.pkg”.
2. Follow the macOS Installer steps. Administrator permission is required because the plug-ins are installed for all users.
3. Choose Customize to select Audio Unit, VST3 and/or CLAP.
4. Rescan plug-ins in your DAW.

The installer places:

  /Library/Audio/Plug-Ins/Components/allpassphase.component
  /Library/Audio/Plug-Ins/VST3/allpassphase.vst3
  /Library/Audio/Plug-Ins/CLAP/allpassphase.clap

Uninstall
=========

Open “Uninstall allpassphase.app”, select the formats to remove, then approve the administrator prompt. It removes only the selected allpassphase AU, VST3 and CLAP bundles. User presets and other plug-ins are not removed.

Security note
=============

The plug-in bundles are ad-hoc signed for direct testing and are not notarized with Apple Developer ID. If macOS shows a Gatekeeper warning on first launch, approve the plug-in in System Settings > Privacy & Security, then rescan it in the host.

The installer package and uninstaller app are not Developer ID signed or notarized.
