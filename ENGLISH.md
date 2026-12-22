<p align="center"><a href="README.md">Русский</a>　/　<b>English</b></p>

![AUREON Doubler • Vocal Doubler VST3](assets/hero.png)

<p align="center">
  <a href="https://github.com/meucoz7/AUREON-Doubler/releases/tag/v0.6.0"><img alt="v0.6.0" src="https://img.shields.io/badge/AUREON-v0.6.0-8ff1d4?style=flat-square"></a>
  <img alt="Windows x64" src="https://img.shields.io/badge/Windows-x64-92ddff?style=flat-square">
  <img alt="VST3" src="https://img.shields.io/badge/VST3-24_bit_WAV-b9aeff?style=flat-square">
  <a href="LICENSE"><img alt="AGPL-3.0" src="https://img.shields.io/badge/license-AGPL_3.0-8ff1d4?style=flat-square"></a>
</p>

# AUREON Doubler

Turn a single vocal take into **up to four doubles and a harmony**. Keep the lead centered, pan the doubles apart and add a third to the last line of the chorus. Drag each voice onto its own track as a 24-bit WAV.

**[↓ Download Setup · Windows x64](https://github.com/meucoz7/AUREON-Doubler/releases/latest/download/AUREON-Doubler-Setup.exe)**　·　[Portable VST3 ZIP](https://github.com/meucoz7/AUREON-Doubler/releases/latest/download/AUREON-Doubler-Win64.zip)　·　[Releases](https://github.com/meucoz7/AUREON-Doubler/releases)

## Installation

Close your DAW. Run `AUREON-Doubler-Setup.exe` from the release and choose **Install** or **Update plugin**. Open the VST3 effects list and search for **AUREON Doubler**. If needed, add the folder below and rescan. Run Setup again to uninstall. Recorded and rendered audio stays in place.

Setup is unsigned. For manual installation, extract the ZIP and copy the entire `AUREON Doubler.vst3` folder into your VST3 directory.

| Item | Details |
| --- | --- |
| DAW | Windows x64 · VST3 · tested in REAPER 7.86 |
| Language | Plugin RU · Setup RU / EN |
| VST3 | `%LOCALAPPDATA%\Programs\Common\VST3` |
| WAV | Documents → AUREON → Doubler |

## From a vocal take to separate tracks

<p align="center"><img width="410" src="assets/doubler.png" alt="Doubler">　<img width="410" src="assets/layers.png" alt="Layers"></p>

1. **Load a vocal.** Drop a WAV, MP3, FLAC or AIFF file onto the sphere. To capture a track, click the empty sphere, start playback in your DAW and stop at the end of the phrase.
2. **Shape the doubles.** Open the middle control at the bottom. Select 1–4 doubles. Choose a tight, natural, wide or airy preset, then adjust timing, pitch variation and expression.
3. **Pick a harmony.** Choose a third up or down, a fifth up, or an octave up or down. Select **Выкл.** for doubles only. Use **Тон** to override automatic key detection.
4. **Click Сгенерировать** to generate. Compare the original with the mix. Click a glowing point to audition a part, drag it to the timeline, or drag the center to export all layers. If the host rejects drops, use **Папка** to locate the WAVs and import them manually.
5. **Mix the parts.** Keep the lead centered. Pan L and R apart and start each double about 9 dB below the lead. Bring in the harmony until it supports the melody without masking the words.

> [!NOTE]
> Use an isolated, monophonic vocal. Stereo inputs are summed to mono. Processing runs locally without a trained voice model. The plugin previews rendered parts. Add the WAV files to the timeline for the final bounce. For short phrases, check the detected key by ear. Keep the source and rendered files in place while the project references them.

<details>
<summary>Installer and About panel</summary>

![Setup](assets/setup.png)
![About](assets/about.png)

</details>

## Development

[Build from source](BUILD.md) · [Update configuration (RU)](UPDATES.ru.md) · [Issues](https://github.com/meucoz7/AUREON-Doubler/issues)

Reporting a bug? Include your Windows version, DAW, sample rate and reproduction steps. Vocal processing runs locally. Get updates for this build from GitHub Releases.

© 2026 [meucoz7](https://github.com/meucoz7) · [AGPL-3.0-only](LICENSE) · [JUCE 8.0.6](JUCE-LICENSE.md)
