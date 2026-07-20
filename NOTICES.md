# Third-Party Notices

HYPERLUST incorporates the following third-party software. This file is referenced by the [EULA](../docs/legal/EULA.md) (Section 6) and should ship alongside any distributed build.

## JUCE
JUCE is used as the plugin framework (audio processing, GUI, plugin format wrappers). Licensed under the JUCE End-User License Agreement — HYPERLUST requires a paid JUCE license (Indie tier or above) for closed-source commercial distribution, since it is not released under the JUCE GPLv3 option. **[TBD: confirm current JUCE license tier/status before release.]**
https://juce.com/juce-6-licence/

## Avid AAX SDK
Copyright © 2024 Avid Technology Inc. Used under the Avid AAX SDK License Agreement (commercial track — see the license file at `aax-sdk-2-9-0/LICENSE.txt`), which requires registration with the Avid Developer Program. Not distributed under the SDK's alternate GPLv3 option, which is incompatible with closed-source distribution.
https://developer.avid.com/aax

## Rubber Band Library
Used for the octave/pitch-shifting engine. The open-source build is GPL-2.0-or-later; **a commercial license from Particular Programs Ltd is required before this software can be distributed as closed-source** (see Notion Action Item "Purchase commercial Rubber Band Library license" — not yet purchased as of this writing). Do not ship a build linked against the GPL build in any commercial release.
https://breakfastquay.com/rubberband/

## [TBD: confirm and add]
- Exact JUCE modules in use and their individual license implications (some JUCE modules have additional third-party dependencies of their own — check `JuceLibraryCode/` module list).
- Any font files bundled with the UI, if/when a custom typeface is added.
- Any additional DSP/utility libraries added after this file was written — keep this list current as the codebase changes.
