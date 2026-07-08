# Professional Testing & Feedback Request
## HYPERLUST Fuzz Plugin — Phase 1 Build

---

## Subject Line (for email):
**HYPERLUST Fuzz Plugin Phase 1 Testing — Professional Feedback Request**

---

## Email Body:

---

Hi [Producer/Engineer/Guitarist Name],

I'm developing **HYPERLUST**, a professional-grade fuzz plugin for modern aggressive production. We're at Phase 1 testing stage and I'd like your feedback as a professional who understands tone, workflow, and production quality.

### What Is HYPERLUST?

A modern fuzz/distortion plugin designed for:
- **Guitarists**: Heavy, aggressive, competitive tones
- **Producers**: Bass enhancement, drum destruction, synth character
- **Mix Engineers**: Parallel processing, tone sculpting, aggressive color

**Target Sound**: Modern aggressive (think djent, industrial, modern metal, experimental production)

**Platform**: Mac AU / VST3 (Windows/Linux coming)

---

## What's Ready for Testing (Phase 1)

This build focuses on **core DSP quality** before adding more fuzz modes. It includes:

✅ **Professional Input Stage**
- 20Hz DC blocking filter (removes rumble, transparent)
- Input gain control (-12 to +12 dB) for precise staging
- Mode-based input compensation (-10dBV or +4dBu)

✅ **Quality Anti-Aliasing**
- Default 2x oversampling with high-quality filters
- Optional 1x (fast) or 4x (maximum quality) modes
- Optimized for clean, transparent distortion

✅ **Three Fuzz Character Modes**
- Mode I: Aggressive (saturated, hot)
- Mode II: Scooped (vintage, compressed)
- Mode III: Vintage (classic character)

✅ **Professional Tone Sculpting**
- 3-band EQ (Bass -12/+12 dB, Treble, Mid)
- Parametric mid control (200Hz-2.8kHz)
- Stereo width control (0-200%)

✅ **Advanced Processing**
- Wet/Dry mix (parallel processing capability)
- Phase invert toggle
- Safety limiter (optional)
- Output level control (-24/+24 dB)

---

## Why We Need Your Feedback

**This is NOT a finished product.** We're testing:

1. **Audio Quality**: Does the fuzz sound professional, transparent, and inspiring?
2. **DSP Integrity**: Any artifacts, aliasing, phase issues, or glitches?
3. **Workflow**: Are controls intuitive and useful?
4. **CPU Efficiency**: Acceptable for live/production work?
5. **Direction**: Which new fuzz modes would you find most useful?

Your feedback directly shapes Phase 2 development.

---

## Testing Expectations (30-60 minutes total)

### Quick Start (5 min)
1. Load plugin on an audio track in your DAW
2. Play your favorite riff/beat through it
3. Try a few knob tweaks

### Structured Testing (20-40 min)
- **Test 1**: Basic audio integrity with guitar/bass DI
- **Test 2**: Input gain staging (how it affects tone)
- **Test 3**: Low-end response and DC blocking
- **Test 4**: Oversampling comparison (1x vs 2x vs 4x)
- **Test 5**: Tone control interaction
- **Test 6**: Wet/Dry mix for parallel processing
- **Test 7**: Safety limiter (peaks/dynamics)
- **Test 8**: Stereo width control
- **Test 9**: Your own "favorite tone" (creative use)

**Detailed test procedures**: See attached `PHASE_1_TESTING_SURVEY.md`

### Feedback Form (5-10 min)
Answer the critical questions on the survey document.

---

## Installation

### macOS:
```
AU Plugin:   ~/Library/Audio/Plug-Ins/Components/HYPERLUST.component
VST3 Plugin: ~/Library/Audio/Plug-Ins/VST3/HYPERLUST.vst3
```

**Location**: Will be provided in plugin build folder  
**DAW Compatibility**: Logic Pro X, Ableton Live, Reaper, Studio One, Cubase, Pro Tools (AAX coming)

### Setup:
1. Scan for plugins in your DAW
2. Create an audio track
3. Insert HYPERLUST as an effect
4. Load audio or use DI input

---

## What We're Asking For

### Required Feedback:
1. **Build Status**: Did it install and work?
2. **Audio Quality** (1-10 scale): How does it sound?
3. **Biggest Issue** (if any): What's broken or limiting?
4. **Input Gain Usefulness**: Does the new control help workflow?
5. **Oversampling Default**: Is 2x the right balance? (vs 1x or 4x)
6. **DAW Stability**: Any crashes, glitches, or audio dropouts?
7. **CPU Usage**: % used in Activity Monitor / DAW meter

### Optional But Valuable:
- [ ] **Fuzz Mode Preferences**: Which new modes would you use?
  - Gated (tight, modern, djent/metal)
  - Octave (synth-like, Hendrix character)
  - Bit Crusher (lo-fi, digital, industrial)
  - Big Muff (sustained, scooped, doom/stoner)
  - Fuzz Face (responsive, classic blues/rock)

- [ ] **Reference Tones**: Any specific artist/song sounds you want emulated?
- [ ] **Workflow Suggestions**: What would make it easier to use?
- [ ] **Missing Features**: Anything critical you'd expect?

### Creative Use:
- Try it on unexpected sources (drums, vocals, bass, synths)
- Push it to extreme settings
- Compare with commercial alternatives
- Trust your ear — tell us what works and what doesn't

---

## Phase 2 Direction

Your feedback will directly influence what we build next. Phase 2 options:

### Fuzz Mode Expansion
Add 2-3 of these character modes based on feedback:
- Gated distortion (tight, percussive)
- Octave shifter (synth, doubled sounds)
- Bit crusher (digital, extreme)
- Big Muff emulation (classic tone)
- Fuzz Face emulation (responsive, dynamic)

### Tone Shaping Upgrade
- Multi-band EQ expansion
- Presence/resonance controls
- Pre/post EQ switching
- Surgical filtering

### Advanced Features
- Parallel processing enhancements
- Mid/Side processing
- Modulation/LFO (optional)
- Professional preset library (30+ factory presets)

**Your input determines the priority.**

---

## Important Notes

### Known Limitations (Phase 1):
- ⚠️ Octave shifter disabled (Phase 5 feature — we're focusing on core fuzz quality)
- ⚠️ Preset system minimal (coming in Phase 3)
- ⚠️ No visualization/meters yet (Phase 4 UI overhaul)
- ⚠️ Windows/Linux builds TBA

### Support:
- Questions about testing? Reply to this email
- Plugin crashes? Please send `crash log` + DAW + exact steps to reproduce
- Feature suggestions? We'd love to hear them

---

## Timeline

**Phase 1 Testing**: Jan 13-17, 2026  
**Phase 2 Dev**: Jan 17-24 (fuzz modes based on feedback)  
**Phase 3**: Tone shaping & presets  
**Phase 4**: UI/UX overhaul with visualizations  
**Phase 5**: Advanced features & polish  
**Release Target**: Early February 2026

---

## How to Submit Feedback

**Option 1: Fill Survey Document**
Complete the attached `PHASE_1_TESTING_SURVEY.md` with your findings and email back.

**Option 2: Quick Email Response**
Reply with:
```
1. Build Status: [✅ Success / ❌ Issue]
2. Audio Quality: [1-10]
3. Biggest Issue: [describe or "None"]
4. Input Gain: [Useful / Not needed]
5. Fuzz Modes: [Pick 2-3: Gated / Octave / BitCrusher / BigMuff / FuzzFace]
6. Reference Tones: [e.g., "Like Tool's heavy tone" or "N/A"]
7. CPU Usage: [~X% on average]
8. Other Notes: [anything else]
```

**Deadline**: Friday Jan 17, 2026 (so we can implement Phase 2)

---

## Why Your Input Matters

This plugin is being built specifically for professional producers, engineers, and musicians who want:
- ✅ Modern, aggressive tone
- ✅ Transparent, quality DSP
- ✅ Intuitive, fast workflow
- ✅ Production-ready tools

That's YOU. Your feedback determines whether we nail it or miss the mark.

---

## Questions Before You Start?

Feel free to reach out:
- "What DAW should I test in?" → Your preferred DAW
- "I'm getting X error" → Send full error description + DAW version
- "Can you explain [control]?" → See PHASE_1_TESTING_SURVEY.md detailed descriptions

---

## Thank You!

Thanks for taking time to test HYPERLUST. Professional feedback like yours is what separates great plugins from good ones.

Looking forward to your thoughts.

**Build: PHASE 1 (Jan 13, 2026)**  
**Your Feedback Deadline: Jan 17, 2026**

---

Best,  
[Your Name]  
HYPERLUST Plugin Developer

---

### Attachments:
1. `PHASE_1_TESTING_SURVEY.md` — Detailed testing procedures & questions
2. `HYPERLUST.component` or `HYPERLUST.vst3` — Plugin build
3. `README.md` — Quick start guide (if available)

---

## P.S.

If you find something amazing with HYPERLUST, we'd love to hear about it. If you find something broken, even better — that's exactly what Phase 1 testing is for.

Trust your ears. Be honest. Help us build something great.

