# Build AUREON Doubler 0.6.2

Open an x64 Developer Command Prompt for Visual Studio 2022 with the C++ build tools, Windows SDK, CMake, Ninja, Git and .NET Framework 4.8. Run from the repository root.

```bat
git clone --branch 8.0.6 --depth 1 https://github.com/juce-framework/JUCE.git source\JUCE
cmake -S source -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="/O2 /DNDEBUG /utf-8"
cmake --build build --parallel 4
copy /Y project.json build\project.json
copy /Y project.json "build\Doubler_artefacts\Release\VST3\AUREON Doubler.vst3\Contents\Resources\project.json"
build\Preview.exe assets\doubler.png
installer\build.cmd
```

The VST3 bundle is under `build\Doubler_artefacts\Release\VST3`. Setup embeds the x64 module and its metadata plus project.json. The installer build script writes the EXE to the repository root. Attach it to a GitHub Release. Keep the source for that version available alongside the release.

This project uses JUCE 8.0.6. See [JUCE licensing information](JUCE-LICENSE.md). The JUCE notice applies to JUCE. AUREON Doubler code is licensed under [AGPL-3.0-only](LICENSE).
