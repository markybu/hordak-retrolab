# Licensing

This file records the licence situation of HORDAK RETROLAB's dependencies. It is an engineering
summary, not legal advice. Read the linked licence texts, and get your own legal advice before
shipping a commercial product.

## JUCE 9.0.5 (framework)

- Version: 9.0.5, tag commit `d60b7a7` (full hash `d60b7a78030661574a615b586d9325ba7a7fa7dd`).
- Licence: dual-licensed under **AGPLv3** or the **commercial JUCE 9 licence**
  (<https://juce.com/legal/juce-9-licence/>). Source: `LICENSE.md` in the JUCE repository.
- Implications:
  - If the project is distributed under AGPLv3, its source must be made available under AGPLv3
    terms. AGPLv3 also covers use over a network.
  - If the plugin is distributed closed-source, or under terms that AGPLv3 does not allow, a
    commercial JUCE licence is likely required. The thresholds and conditions are in the JUCE 9
    licence. Check them before release.
- **Open decision for the owner:** which licence this project ships under (AGPLv3 or commercial
  JUCE). No release exists yet, so development can continue.

## Steinberg VST3 SDK

- Bundled inside JUCE at `modules/juce_audio_processors_headless/format_types/VST3_SDK/`.
- Licence: MIT License, Copyright (c) 2025 Steinberg Media Technologies GmbH.
- "VST" is a Steinberg trademark. Follow Steinberg's trademark guidelines in product names and
  marketing.

## Steinberg ASIO SDK

- Used by JUCE's ASIO support on Windows (`juce_audio_devices`). Not used on Linux or macOS.
- The SDK's licence text offers two options: the Steinberg ASIO SDK licence, or GPL-3.0.
- HORDAK RETROLAB is an effect plugin and does not need ASIO. Review this licence before
  distributing Windows Standalone builds.

## Linux system libraries (linked dynamically, not shipped)

- On Linux, the Standalone links ALSA (`libasound`), FreeType and fontconfig from system
  packages. They are not part of this repository. Check their licences before distributing
  Linux binaries.

## Other JUCE dependencies

- The full inventory, with versions and licences, is the SPDX SBOM shipped with JUCE
  (`JUCE.spdx.json` in the JUCE checkout).

## HORDAK RETROLAB source code

- Licence: **not yet chosen** (see the open decision above).
- All DSP and UI code in `Source/` is original. It does not copy code, samples, presets or
  artwork from XLN Audio RC-20 Retro Color or Arturia Tape MELLO-FI.
