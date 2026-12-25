# Fremde Bestandteile

Alle Bestandteile liegen als Git-Submodule an festen Commits aus den offiziellen Repositories.

## Im Plug-in enthalten

| Bestandteil | Stand | Lizenz | Lizenztext |
| --- | --- | --- | --- |
| [VST 3 SDK](https://github.com/steinbergmedia/vst3sdk) | 3.8.1 Build 84, `3cdf9ca5` | MIT | `external/vst3sdk/LICENSE.txt` |
| [VSTGUI](https://github.com/steinbergmedia/vstgui) (Teil des VST 3 SDK) | `5db27225` | BSD-3-Clause | `external/vst3sdk/vstgui4/LICENSE` |
| [ARA SDK](https://github.com/Celemony/ARA_SDK): API und Library | 2.3.0, `0005c532` | Apache-2.0 | `external/ARA_SDK/ARA_Library/LICENSE.txt`, Hinweise in `external/ARA_SDK/NOTICE.txt` |
| [cpp-httplib](https://github.com/yhirose/cpp-httplib) | 0.72.0, `57330276` | MIT | `external/cpp-httplib/LICENSE` |
| [JSON for Modern C++](https://github.com/nlohmann/json) | 3.12.0, `55f93686` | MIT | `external/json/LICENSE.MIT` |

## Nur in den Prüfprogrammen

ARATestHost stammt aus den ARA Examples (Apache-2.0) und nutzt ICST AudioFile (BSD-2-Clause), cpp-base64 (zlib-ähnlich) und pugixml (MIT). Nichts davon steckt im Plug-in.

VST ist eine Marke der Steinberg Media Technologies GmbH.
