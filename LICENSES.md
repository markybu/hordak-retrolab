# Licensing

This file records the licence situation of HORDAK RETROLAB's dependencies. It is an engineering
summary, not legal advice. Read the linked licence texts, and get your own legal advice before
shipping a commercial product.

## JUCE 9.0.5 (framework)

- Version: 9.0.5, tag commit `d60b7a7` (full hash `d60b7a78030661574a615b586d9325ba7a7fa7dd`).
- Licence: dual-licensed under **AGPLv3** or the **commercial JUCE 9 licence**
  (<https://juce.com/legal/juce-9-licence/>). Source: `LICENSE.md` in the JUCE repository, which was read in full on 2026-12-12.
- Implications:
  - If the project is distributed under AGPLv3, its source must be made available under AGPLv3
    terms. AGPLv3 also covers use over a network.
  - If the plugin is distributed closed-source, or under terms that AGPLv3 does not allow, a
    commercial JUCE licence is likely required. The thresholds and conditions are in the JUCE 9
    licence. Check them before release.
- **Decision (2026-12-15):** the owner chose AGPLv3 for this project, so JUCE is used under its AGPLv3
  option. The project is licensed under AGPL-3.0, version 3 (see `LICENSE`). The commercial JUCE licence is not used.
  As read on 2026-12-15, the JUCE 9 page presents AGPLv3 as a route separate from the commercial tiers, so their
  revenue caps do not apply to it. The page does not restate the AGPLv3 terms. Check the page before any sale.

### The JUCE 9 terms, as of 2026-12-12

This is a summary of the JUCE 9 licence page, found by search and read on 2026-12-12. It is not legal advice, and
the licence page is the authority.

- **Free Starter tier:** up to USD 20,000 of revenue or funding over the trailing 12 months. Caps are tested daily.
- **Indie (paid):** up to USD 300,000. USD 40 a month per developer seat, or USD 800 once per seat.
- **Pro (paid):** no revenue limit. USD 175 a month per seat, or USD 3,500 once per seat.
- **Educational (free):** no revenue limit, but only for educational or academic use. Commercial use is barred.
- Plugin sales count towards the cap. Seats are per developer who works on code that uses the framework, not per end user.
- The paid tiers are tied to revenue and seats. The summary found nothing that ties them to open or closed source.
  It also found no statement of what AGPLv3 requires of the source. Read the AGPLv3 text for that.
- Going over a cap means upgrading, or stopping work on the product, at once.

### JUCE's note for AI tools

JUCE's README asks AI assistants and LLM-based tools that generate or explain JUCE code to read `LICENSE.md` in full and to
inform their users that a commercial JUCE licence may be required. The assistant that wrote this code gave that notice to the
owner on 2026-12-12.

Sources: the JUCE 9.0.5 repository's `LICENSE.md` and `README.md`; the JUCE 9 End User Licence Agreement at
<https://juce.com/legal/juce-9-licence/>.

## Steinberg VST3 SDK

- Bundled inside JUCE at `modules/juce_audio_processors_headless/format_types/VST3_SDK/`.
- Licence: MIT License, Copyright (c) 2025 Steinberg Media Technologies GmbH.
- "VST" is a Steinberg trademark. Follow Steinberg's trademark guidelines in product names and
  marketing.

## Test tools (not shipped with the plugin)

- **pluginval** (Tracktion Corporation), v2.0.0: GPLv3. Built from source to test the plugin. The plugin does not link it and
  it is not shipped, so its licence does not apply to the plugin. The local build has one code change and no embedded validator
  (see DEVELOPMENT_LOG.md, 2026-12-12).
- **Steinberg VST3 validator:** built from the SDK repository at commit `3cdf9ca`. Its `LICENSE.txt` is the MIT License
  (Copyright (c) 2026 Steinberg Media Technologies GmbH). Not shipped with the plugin.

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

- Licence: **AGPL-3.0, version 3** (see `LICENSE`), chosen by the owner on 2026-12-15.
- All DSP and UI code in `Source/` is original. It does not copy code, samples, presets or
  artwork from XLN Audio RC-20 Retro Color or Arturia Tape MELLO-FI.
