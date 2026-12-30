# Third-party references and components

## References

Fusion Papyrus follows the function names, parameters and behaviour of the projects below, so scripts written for them can
be ported. Their public sources were read to learn what each function does. The code here is our own, except the functions
listed under "Adapted code".

| Project | Version read | License | Script |
| --- | --- | --- | --- |
| [AnhNVSE](https://github.com/anhatthezoo/AnhNVSE) | 1.30 | GPL-3.0 | `Fusion:Anh`, `Fusion:AnhSupport` |
| [hNVSE](https://github.com/DuncanWasHere/hNVSE) | 1.20 | LGPL-2.1 | `Fusion:hNVSE` |
| [JIP LN NVSE](https://github.com/jazzisparis/JIP-LN-NVSE) | 57.30, commit `5a30ac4` | GPL-3.0 | `Fusion:JIP` |
| [JohnnyGuitar NVSE](https://github.com/carxt/JohnnyGuitarNVSE) | commit `c9c5f21` | LGPL-2.1-only | `Fusion:JohnnyGuitar` |
| [kNVSE](https://github.com/korri123/kNVSE) | commit `6cfd511` | none stated | `Fusion:kNVSE` |
| [SKSE64](https://skse.silverlock.org/) | 2.3.1 | its own terms | `Fusion:SKSE`, `Fusion:SKSEMissing` |
| [SUP NVSE Plugin](https://github.com/TommInfinite/SUP-NVSE-PLUGIN) | 3.20 | none stated | `Fusion:SUP` |
| [xNVSE](https://github.com/xNVSE/NVSE) | 6.4.9 | none stated | `Fusion:NVSE` |

`Fusion:FO76`, `Fusion:Starfield`, `Fusion:Skyrim` and `Fusion:Geck` use the function names of Bethesda Game Studios'
own scripting languages. `Fusion:Frontier` names two commands of the Fallout: The Frontier plugin, and
`Fusion:UI.ShowBookMenu` one of Book Menu Restored.

## Adapted code

| Here | From | License |
| --- | --- | --- |
| `V3Normalize`, `V3Cross`, `QNormalize`, `QFromAxisAngle`, `QFromEuler`, `QToEuler` and `QInterpolate` in `src/NVSEPure.h` (the vector and quaternion functions of `Fusion:NVSE`) | Algohol, as included in [xNVSE](https://github.com/xNVSE/NVSE). Copyright (c) 2007 by entim. | MIT (below) |
| `RgbToHsv` and `HsvToRgb` in `src/JohnnyGuitarPure.h` (the color conversions of `Fusion:JohnnyGuitar`) | [JohnnyGuitar NVSE](https://github.com/carxt/JohnnyGuitarNVSE), `fn_math.cpp` | LGPL-2.1, used here under the GPL version 3 as its section 3 allows |

## F4SE

[F4SE](https://github.com/ianpatt/f4se) loads this plugin. Nothing of it is redistributed.

## Fetched at build time

Not in this repository. xmake downloads these, and their licenses apply to the built DLL.

| Component | Copyright | License |
| --- | --- | --- |
| [spdlog](https://github.com/gabime/spdlog) 1.16.0 | Copyright (c) 2015-present, Gabi Melman & spdlog contributors | MIT (below) |
| [toml11](https://github.com/ToruNiina/toml11) 4.4.0 | Copyright (c) 2017-now Toru Niina | MIT (below) |
| [nlohmann/json](https://github.com/nlohmann/json) | Copyright (c) 2013-2025 Niels Lohmann | MIT (below) |

The submodules [CommonLibF4](https://github.com/Dear-Modding-FO4/commonlibf4) (GPL-3.0) and
[Fusion Framework](https://github.com/Bryant-21/fusion-framework-fo4) (GPL-3.0, with
[MinHook](https://github.com/TsudaKageyu/minhook), BSD 2-Clause) keep their own notices.

## License texts

### MIT License

Algohol, spdlog, toml11 and nlohmann/json, each with its copyright line above.

```text
Permission is hereby granted, free of charge, to any person
obtaining a copy of this software and associated documentation
files (the "Software"), to deal in the Software without
restriction, including without limitation the rights to use,
copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following
conditions:

The above copyright notice and this permission notice shall be
included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
OTHER DEALINGS IN THE SOFTWARE.
```

### BSD 2-Clause License

MinHook, built into the DLL. Copyright (C) 2009-2017 Tsuda Kageyu. Portions (Hacker Disassembler Engine) Copyright (c)
2008-2009, Vyacheslav Patkov. All rights reserved.

```text
Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

 1. Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
 2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```
