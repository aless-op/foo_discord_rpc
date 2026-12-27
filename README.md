# foo_discord_rpc
A foobar2000 component for Discord Rich Presence integration using the Discord Social SDK

## Features
### Implemented
- Initial foobar2000 component infrastructure.
- Discord Rich Presence integration.
- Track metadata representation (title, artist and album).
- Playback state synchronization.
- Album artwork retrieval using the [Cover Art Archive](https://coverartarchive.org/).
- Album artwork caching.
- iTunes as an additional album artwork source.
- Album artwork visual matching.
### Planned
- Customizable RPC fields.
## Requirements
### Runtime
- Tested on foobar2000 2.26.3 (64-bit)
### Build environment
- Windows 10/11
- Visual Studio Build Tools (MSVC and MSBuild), with the v145 toolset and C++20 support
- CMake
- Ninja (if using the Ninja generator)
### External dependencies
The project uses the following external dependencies:
| Dependency  | Purpose  |
| ------------- | ------------- |
| [foobar2000 SDK](https://www.foobar2000.org/SDK) | foobar2000 component development |
| [Discord Social SDK](https://discord.com/developers/social-sdk) | Discord integration |
| [Windows Template Library (WTL)](https://wtl.sourceforge.io/) | Windows UI and ATL helper functionality used by the foobar2000 SDK |
| [nlohmann/json](https://github.com/nlohmann/json) | JSON parsing and serialization |
| [stb_image](https://github.com/nothings/stb) | JPEG/PNG cover decodification to compare them |

## Building
External dependencies are not included in this repository. They must be obtained separately and placed in the `external/` directory.

### Initial setup
The foobar2000 SDK requires several libraries to be built before compiling the component. From the foobar2000 SDK root directory, run the following commands:
```powershell
msbuild pfc\pfc.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145

msbuild foobar2000\SDK\foobar2000_SDK.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145

msbuild foobar2000\foobar2000_component_client\foobar2000_component_client.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145
```
These libraries only need to be built once, unless the SDK or build configuration changes. The SDK's `shared-x64.lib` is provided precompiled.

Obtaining the Discord Social SDK requires a Discord application created through the Discord Developer Portal. See the [C++ getting started guide](https://docs.discord.com/developers/discord-social-sdk/getting-started/using-c++) for instructions.

WTL, nlohmann/json and stb_image do not require separate compilation.

### Compilation
Configure and build the project using CMake:
```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```
### Packaging
Package the compiled component and Discord Social SDK runtime library:
```powershell
Compress-Archive -Path build\foo_discord_rpc.dll, external\discord_social_sdk\bin\release\discord_partner_sdk.dll -DestinationPath build\foo_discord_rpc.zip -Force

Move-Item build\foo_discord_rpc.zip build\foo_discord_rpc.fb2k-component -Force
```
The resulting `foo_discord_rpc.fb2k-component` file can be installed directly through foobar2000.

## Installation
1. Open the foobar2000 preferences dialog (**File → Preferences** or `Ctrl + P`).
2. Select the **Components** page.
3. Click **Install...** and locate `foo_discord_rpc.fb2k-component`, or drag the file into the component list.
4. Click **OK**. foobar2000 will prompt you to restart to load the component.
5. Confirm the restart.

## License
This project is licensed under the terms of the [MIT License](LICENSE).

Third-party dependencies are subject to their respective licenses.
