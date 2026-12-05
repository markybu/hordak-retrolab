# Changelog

## [0.2.0] — 2026-12-05

Rebuilt from the master specification after the earlier repository was lost. The earlier commit
history is not available.

### Added
- CMake project with a `juce_add_plugin` target (VST3 and Standalone), JUCE 9.0.5. JUCE is fetched
  by tag when no checkout is present.
- `HordakRetroLabProcessor`: `AudioProcessorValueTreeState` with no parameters yet, and stereo
  pass-through audio.
- `HordakRetroLabEditor`: placeholder window (resizable, title only).
- `Scripts/backup.sh`: zip backup of the repository, including `.git`, with a zip test and a
  SHA-256 file.
- Project documents: README, ARCHITECTURE, LICENSES, PROJECT_STATUS, DEVELOPMENT_LOG,
  NEXT_STEPS, CHANGELOG.

### Known limitations
- No audio processing yet. Audio passes through unchanged.
- Built and run on Linux x86_64 only.
