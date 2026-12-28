# MEMENTO

MEMENTO is a work-in-progress single-player dark magic and horror mod for Grand Theft Auto VI. An unfamiliar phone app sells single-use spells. Choose one on the weapon wheel, hold the trigger to aim and release to cast. Charges, a shared cooldown and reputation costs limit repeated use.

**Pre-alpha · source preview · NO GAME FILES**

This is a reviewable subset of the gameplay code. There is no playable build or installer here.

## What has been playtested

Earlier private builds have been tested in single-player gameplay with the phone shop, wheel and four spells. Individual tests cover different builds. The exact source snapshot here has only been checked offline.

| Spell | In-game behavior | Source to inspect |
| --- | --- | --- |
| MANUS | Lift and throw a pedestrian or vehicle. Holding too long overloads the target. | [Lift and release](src/lift.hpp) |
| TEMPUS | Slow movement in a blue field with a 15 m radius. The target speed is 30% of normal. | [Motion scaling and restoration](src/pace.hpp) |
| APOCALYPSIS | Call down a meteor shower outdoors within a 12.5 m radius. | [Area and impact calculations](src/area.hpp) |
| FUROR | Incite fights between eligible nearby NPCs in a 90-degree cone up to 35 m ahead. The group costs one charge upon confirmation. | [Cone and group timer](src/cone.hpp), [eligibility feedback](src/admission.hpp) |

The FUROR head particles are experimental. OLEUM is a reserved, unavailable slot. Affinity and more advanced horror encounters are roadmap ideas.

## Inspect and test the code

Start with [wheel selection](src/selection.hpp), [purchases and charges](src/grimoire.hpp) and [shop feedback](src/shop_copy.hpp). Each top-level C++ file is a standalone test with its own entry point. Assertions must stay enabled. Use a C++17 compiler and standard library. The tests do not require a game, SDK or user profile.

Example in PowerShell with Zig 0.14.1 on PATH, from this directory. The executable is written outside the source tree.

~~~powershell
$out = Join-Path ([IO.Path]::GetTempPath()) ("memento-" + [guid]::NewGuid().ToString("N") + ".exe")
zig c++ -std=c++17 -UNDEBUG rc_test.cpp -o $out
if ($LASTEXITCODE) { throw "Compilation failed" }
& $out
if ($LASTEXITCODE) { throw "Test failed" }
~~~

The example checks purchase confirmation and stock using a simulated wallet. It cannot verify the phone UI, gameplay performance, engine cleanup or rendering.

## Integration and distribution

The private Windows plugin uses the ViceHook API on [VISE 1.1.0](https://github.com/letilav0/VISE/releases/tag/v1.1.0). It has a separate integration layer for input, phone rendering, game entities and save isolation. This preview omits that layer, third-party SDKs and plugins, build and launch scripts, private QA tools and all art, audio and game data. Installing the SDK alone will not turn these tests into a plugin.

This is an independent fan project. The source code in this repository is licensed under the [MIT License](LICENSE) and will remain open source.
