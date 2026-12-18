# Third-party parts

flotsam is GPL-3.0 ([LICENSE](LICENSE)). These parts come from elsewhere and keep their own licences.
An install puts every file named in the Text columns into `/usr/share/licenses/flotsam/`. CC BY 4.0 is
given by its link.

| What | From | Version | Licence | Text |
| --- | --- | --- | --- | --- |
| Inter font, `settings-app/RES/InterVariable.ttf` (built into the settings app) | [rsms/inter](https://github.com/rsms/inter) | 4.001 (release v4.1) | OFL-1.1 | [licenses/Inter-OFL.txt](licenses/Inter-OFL.txt) |
| Lora font, `settings-app/RES/Lora-Regular.ttf` (built into the settings app) | [cyrealtype/Lora-Cyrillic](https://github.com/cyrealtype/Lora-Cyrillic) | 3.008 | OFL-1.1 | [licenses/Lora-OFL.txt](licenses/Lora-OFL.txt) |
| Symbols Nerd Font, `fonts/SymbolsNerdFont-Regular.ttf`, unmodified | [ryanoasis/nerd-fonts](https://github.com/ryanoasis/nerd-fonts), `NerdFontsSymbolsOnly` | 3.5.1 | MIT; its glyph sets keep theirs (below) | [fonts/LICENSE](fonts/LICENSE) (installed as `SymbolsNerdFont-MIT.txt`) |
| `lyricsmpris/`: a C++ rewrite of LyricsMPRIS-Rust by enhaoswen in Tide Island | [BEST8OY/LyricsMPRIS-Rust](https://github.com/BEST8OY/LyricsMPRIS-Rust) | rewrite: Tide Island commit 66caeb6 | MIT, Copyright (c) 2025 BEST8OY | [licenses/LyricsMPRIS-Rust-MIT.txt](licenses/LyricsMPRIS-Rust-MIT.txt) |

## Glyph sets in Symbols Nerd Font

From Nerd Fonts v3.5.1: the table in
[src/glyphs/README.md](https://github.com/ryanoasis/nerd-fonts/blob/v3.5.1/src/glyphs/README.md), the
[license audit](https://github.com/ryanoasis/nerd-fonts/blob/v3.5.1/license-audit.md) and the licence
files in [src/glyphs](https://github.com/ryanoasis/nerd-fonts/tree/v3.5.1/src/glyphs). The copyright
lines are those of these licence files. [licenses/SymbolsNerdFont-glyph-sets.txt](licenses/SymbolsNerdFont-glyph-sets.txt)
holds the files of all sets but Codicons, whose file is the plain CC BY 4.0 text.

| Glyph set | Upstream | Version | Licence | Copyright | Text |
| --- | --- | --- | --- | --- | --- |
| Codicons | [microsoft/vscode-codicons](https://github.com/microsoft/vscode-codicons) | 0.0.45 | CC BY 4.0 | none in the file | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| Devicons | [devicons/devicon](https://github.com/devicons/devicon) | 2.17.0 | MIT | no licence file | none |
| extraglyphs | [source-foundry/Hack](https://github.com/source-foundry/Hack) | | MIT | no licence file | none |
| Font Awesome (icons, from its SVGs) | [FortAwesome/Font-Awesome](https://github.com/FortAwesome/Font-Awesome) | 6.5.1 | CC BY 4.0 | Fonticons, Inc. (https://fontawesome.com) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), glyph-sets file |
| Font Awesome Extension | [AndreLZGava/font-awesome-extension](https://github.com/AndreLZGava/font-awesome-extension) | 0.0.3 | MIT | no licence file | none |
| Font Logos | [lukas-w/font-logos](https://github.com/lukas-w/font-logos) | 1.3.0 | "unlicensed", as Nerd Fonts has it | no licence file | none |
| Material Design Icons | [Templarian/MaterialDesign-Font](https://github.com/Templarian/MaterialDesign-Font) | Oct 6, 2022 | Apache-2.0 | none; "the Pictogrammers icon group" | [licenses/Apache-2.0.txt](licenses/Apache-2.0.txt), glyph-sets file |
| Octicons | [primer/octicons](https://github.com/primer/octicons) | 18.3.0 | MIT | Copyright (c) 2023 GitHub Inc. | glyph-sets file |
| Seti and original | [jesseweed/seti-ui](https://github.com/jesseweed/seti-ui) | 0.8.1 | MIT | no licence file | none |
| Pomicons | [gabrielelana/pomicons](https://github.com/gabrielelana/pomicons) | 1.001 | OFL-1.1, Reserved Font Name Pomicons | Copyright (c) 2021, Gabriele Lana | glyph-sets file |
| Powerline Extra | [ryanoasis/powerline-extra-symbols](https://github.com/ryanoasis/powerline-extra-symbols) | 1.200 | MIT | Copyright (c) 2016 Ryan L McIntyre | glyph-sets file |
| Powerline Symbols | [powerline/powerline](https://github.com/powerline/powerline) | 1.000 (about 2013) | MIT ("Free License" in the audit) | Copyright 2013 Kim Silkebækken and other contributors | glyph-sets file |
| Power Symbols IEC | [jloughry/Unicode](https://github.com/jloughry/Unicode) | Feb 2015 | MIT | no licence file | none |
| Weather Icons | [erikflowers/weather-icons](https://github.com/erikflowers/weather-icons) | 2.0.10 (1.100) | OFL-1.1 | "Copyright (c) &lt;dates&gt;, &lt;Erik Flowers&gt;", the template's placeholders as in the file | glyph-sets file |
