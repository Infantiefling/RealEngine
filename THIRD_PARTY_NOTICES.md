# Third-party software and media

The root MIT license applies to original project code; it does not replace the following licenses. / Корневая лицензия MIT относится к авторскому коду и не заменяет условия ниже.

| Component | Version | License | Source / license notice |
| --- | --- | --- | --- |
| raylib | 5.5 | zlib/libpng | [Upstream LICENSE](https://github.com/raysan5/raylib/blob/5.5/LICENSE) |
| Dear ImGui | v1.92.7-docking | MIT | [Upstream LICENSE.txt](https://github.com/ocornut/imgui/blob/v1.92.7-docking/LICENSE.txt) |
| rlImGui | Raylib_5_5 | zlib | [Upstream source](https://github.com/raylib-extras/rlImGui/tree/Raylib_5_5) |
| nlohmann/json | v3.12.0 | MIT | [Upstream LICENSE.MIT](https://github.com/nlohmann/json/blob/v3.12.0/LICENSE.MIT) |
| Noto Sans | bundled TTF | SIL Open Font License 1.1 | [Bundled OFL notice](src/editor/fonts/OFL.txt) |
| RealDash PNG/WAV | project media | CC0 1.0 Universal | [Game guide](examples/realdash/README.md), [CC0 legal code](https://creativecommons.org/publicdomain/zero/1.0/legalcode) |

Dependencies are fetched from their upstream repositories by CMake. Their copyright and license notices remain applicable, including notices for bundled transitive components. The build copies the Noto Sans OFL notice to `editor-fonts/` and the nlohmann/json MIT notice to `licenses/` next to the executable. If distributing compiled binaries, include all applicable dependency and font notices from the actual fetched versions; this table of links is not a substitute for the required license texts.

RealDash media in `assets/realdash/` is declared CC0 in the existing game guide. The graphics and sound generators are in `examples/realdash/tools/`; they use the Node.js standard library. The game is inspired by Geometry Dash mechanics, but its artwork and sounds are procedural project resources, not extracted game files. Geometry Dash is not affiliated with this project.

Editor styling and icons are implemented in source code; the icon shapes are drawn by ImGui rather than supplied by an additional icon library.
