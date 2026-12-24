**Vinegar 1.0.0 for macOS** – a free 303-style bass synth. Universal (Intel + Apple Silicon): VST3, Audio Unit and Standalone.

**Install** (you only need the format your DAW uses; Logic and GarageBand use the Audio Unit)
- `Vinegar.vst3` → `/Library/Audio/Plug-Ins/VST3`
- `Vinegar.component` → `/Library/Audio/Plug-Ins/Components`
- `Vinegar.app` → `/Applications`

**Vinegar is not notarized by Apple, so macOS blocks it at first.** Open Terminal and run the line for what you installed:

```
sudo xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/VST3/Vinegar.vst3
sudo xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/Components/Vinegar.component
sudo xattr -dr com.apple.quarantine /Applications/Vinegar.app
```

Then restart your DAW and rescan plugins.
