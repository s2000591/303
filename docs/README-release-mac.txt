VINEGAR - free 303-style bass synth (VST3 + AU + Standalone, macOS, Intel and Apple Silicon)

INSTALL
  1. VST3:        copy "Vinegar.vst3" to       /Library/Audio/Plug-Ins/VST3
     Audio Unit:  copy "Vinegar.component" to  /Library/Audio/Plug-Ins/Components
     Standalone:  copy "Vinegar.app" to        /Applications
     (In Finder: Go -> Go to Folder... and paste the path.)
     You only need the format your DAW uses. Logic and GarageBand use the Audio Unit.

  2. Vinegar is not notarized by Apple (that needs a paid developer account), so macOS blocks it
     after download. To allow it, open Terminal and run the lines for what you installed:

     sudo xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/VST3/Vinegar.vst3
     sudo xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/Components/Vinegar.component
     sudo xattr -dr com.apple.quarantine /Applications/Vinegar.app

  3. Restart your DAW and rescan plugins.

SLIDE AND ACCENT
  Notes that do not sound act as the 303 flags: hold note 12 (C-1 in Cubase naming) for slide,
  note 14 (D-1) for accent. Both can be changed with LEARN. Velocity >= 100 also accents.

MORE
  Manual, presets and sound demos: https://github.com/s2000591/303/tree/release
  Licence: see LICENSE.txt
