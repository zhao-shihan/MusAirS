# AGENTS.md

Guidance for AI coding agents working in the **MusAirS** repository — a Geant4-based cosmic-ray air shower simulation tool built on the Mustard framework. Humans start from [`README.md`](README.md); the normative coding rules are in [`STYLE.md`](STYLE.md). Mustard and CRMC are external dependencies (installed by the user or built from the CPM cache), not source in this repository.

This file is the single source of agent instructions for this repository. Do not duplicate it into tool-specific files; if a tool requires its own file (for example `CLAUDE.md`), keep that file a thin pointer to this one. Keep this document portable — see [Maintaining this document](#maintaining-this-document).

## Ground rules (read first)

1. **Ask about every decision branch — never assume.** Whenever the request admits more than one reasonable reading, target, behavior, scope, naming, API shape, dependency, or style outcome, stop and ask the human which one they want. This is the default, not a last resort: state the options you see, recommend one if you have a reason to, and wait for the answer. **Do not worry about asking too many questions** — a wrong assumption costs far more than an extra question. The same holds mid-task: if implementing reveals a second reasonable approach or a decision only the human can arbitrate, pause instead of committing to your own interpretation ("I assumed X" is not an acceptable substitute for having asked). Proceed alone only when the task is unambiguous, mechanical, and local.
2. **Never `git add`, `git commit`, `git push`, or create branches/tags unless the human explicitly asks.** Finish the edit, report it, and stop. Do not stage files "helpfully", and do not use `git rm`, `git mv`, `reset`, `rebase`, or `stash` as a shortcut either.
3. **Stay in scope.** Fix what was asked. Do not reformat, rename, or modernize unrelated code while you are in a file.
4. **Ask before structural changes.** New module/public API, dependency or CMake option changes, file moves, or anything touching more than a couple of files: summarize the plan and get agreement first.
5. **Read [`STYLE.md`](STYLE.md) before writing code; run `clang-format -i` on every file you touch before finishing.** The style guide is long, normative where it applies, and deliberately not sampled in full here. The repository has no format-enforcing CI, so an unformatted file will silently reach a PR.
6. **Never hand-edit generated files** (see [Generated files](#generated-files-do-not-edit)). Edit the source of truth, then regenerate.
7. **Every new C++ or CMake file needs the license header** (see [License headers](#license-headers)) and, in headers, `#pragma once`.
8. **Prefer building over guessing.** The dependency graph is large (ROOT/Geant4/CRMC); build the narrowest target that proves your change, and do not reconfigure an existing build tree needlessly.
9. **Do scratch work under `tmp/` — keep the workspace clean.** By default, put logs, temporary scripts, test artifacts, and throwaway build trees under the gitignored `tmp/` directory (for example `tmp/build-ci`), and clean them up when finished. Do not leave unrelated files anywhere else in the workspace; only intentional changes to tracked files should remain.
10. **`build*/`, `install/`, `.cache/`, and `build*/_deps/` are not source.** They are generated build trees, pre-downloaded dependencies, or caches. Never edit, add to, or commit them, and never "fix" a build by patching a dependency in place. `docs/doxygen/html/` is generated documentation.
11. **Keep this document portable.** When editing `AGENTS.md`, never encode local paths, hostnames, usernames, machine-specific version numbers, or the state of a particular build tree. See [Maintaining this document](#maintaining-this-document).

## Working with subagents

When the work is large — a repository-wide mechanical refactor, a broad audit, a migration touching many similar files, or an independent verification pass — the main agent does not have to handle every detail itself. Coordinating a few subagents for well-scoped, tedious but clear tasks is encouraged: it keeps the main agent's context available for design decisions, integration, and the final review.

Delegation works best when each task is independent and its acceptance criteria are obvious. Give every subagent a self-contained brief: the goal, the exact files or ownership boundary, the relevant constraints from this document, the checks that define done, and an instruction to report rather than guess. Assign disjoint file sets, never let two subagents edit the same file concurrently, and keep all API/design decisions — and anything that needs the human — in the main agent. Treat subagent output as a draft: review the diff, run `clang-format` and the relevant build/tests, and verify every claim before accepting it. Subagents are bound by this AGENTS.md too, including the no-git rule and the scope limit. For a small or local change, do the work directly; the coordination overhead is not worth it.

## Where things live

```
AGENTS.md, STYLE.md       Agent instructions and the normative C++ style guide
CMakeLists.txt, cmake/   Top-level build (version, options, install, targets) + build modules
                         (CPM/CRMC discovery, CRMC runtime data and environment scripts, patches)
src/MusAirS/             Application: Geant4 actions, analysis, detector descriptions/definitions,
                         generators, messengers, physics configuration, CLI, data model
src/MusAirSCRMC/         CRMC hadron-physics layer: EPOS.LHC-R and QGSJET-III configuration,
                         physics lists, CRMC service, cross-section data sets and table I/O
src/MusAirSCRMCRNG/      Unified CRMC random-number engine adapter
src/MusAirSGenCRMCXSTable/ Offline inelastic cross-section table generator
tests/                   CTest suite (MusAirS/Testing, MusAirSCRMC/Testing), macros and
                         run-tests.sh simulation regression
scripts/                 Example Geant4 macros, MusAirS.yaml, Python builders and the
                         primary cosmic-ray builder
data/                    Tracked primary-cosmic-ray CSV inputs and CRMC cross-section tables
docs/                    Doxygen configuration (docs/doxygen) and images
build/, install/         Local build/install trees (gitignored; never commit)
.cache/cpm/              CPM source cache (gitignored; never edit)
tmp/                     Gitignored scratch area for logs and throwaway builds
```

Namespace roots mirror the source directories: `MusAirS::` for the application (`Action`, `CLI`, `Data`, `Detector::Description`, `Detector::Definition`, `Generator`, `Messenger`, `Physics`), `MusAirSCRMC::` for the CRMC layer (`EPOSLHCR`, `QGSJETIII`, with nested `impl` namespaces), `MusAirSCRMCRNG::` for the CRMC random-number adapter, and `MusAirSGenCRMCXSTable::` for the table generator. Tests live in `MusAirS::Testing`. Under `MusAirS`, the `Action`, `Generator`, `Messenger` and `Physics` namespaces are inline; the others are not.

| Module | Role |
| --- | --- |
| `MusAirS::Action` | Geant4 user actions and detector construction (`DetectorConstruction`, `ActionInitialization`, event/run/tracking/stepping/stacking actions) |
| `MusAirS::Detector::Description`, `MusAirS::Detector::Definition` | Detector descriptions (atmosphere, Earth, field, world) and their Geant4 construction |
| `MusAirS::Generator`, `MusAirS::Messenger` | Primary cosmic-ray generator and Geant4 UI command messengers |
| `MusAirS::Physics`, top-level `MusAirS`, `MusAirS::CLI` | Common physics-list configuration, cuts, run manager, analysis, warning suppression and CLI |
| `MusAirSCRMC` | CRMC model configuration and physics lists, `CRMCService`, hadronic interactions, transition handling, cross-section data sets and tables |
| `MusAirSCRMCRNG` | Unified CRMC random-number engine bridge used with Mustard's random engine |
| `MusAirSGenCRMCXSTable` | `MusAirSGenCRMCXSTable` executable that builds the CRMC inelastic cross-section tables |

## Toolchain and dependencies

- **Language and compilers:** C++20, no compiler extensions (`CMAKE_CXX_EXTENSIONS OFF`); GCC ≥ 13, Clang ≥ 19, IntelLLVM ≥ 2025, MSVC ≥ 19.50 (requirements are shared with Mustard; the in-tree Mustard CMake warns for unknown compilers or versions below its minima, while MusAirS does not duplicate that check).
- **Build:** CMake ≥ 3.27 + Ninja (or Make); build type defaults to `Release`.
- **Mustard:** ≥ 0.27.102, pinned by `MUSAIRS_MUSTARD_MINIMUM_REQUIRED` in `cmake/MusAirSLookForPackage.cmake`. CPM uses an installed package when a suitable one is found, otherwise the cached tag under `.cache/cpm/mustard`. An in-tree Mustard is configured with MusAirS's unity-build settings, `MUSTARD_USE_FFTW=OFF` and the same MSVC runtime selection; an installed Mustard keeps its own configuration.
- **System dependencies:** ROOT ≥ 6.36 (`Core Imt MathCore Hist Tree ROOTDataFrame ROOTNTuple RIO`), Geant4 ≥ 11.2 (`ui_all`, `gdml`, and `vis_all`), MPI ≥ 4.1; these are discovered by Mustard and propagated through `Mustard::Mustard`. `xz-utils` (`unlzma`) is needed for source-built CRMC and QGSJET-III data installation.
- **CRMC:** v2.2.1 with the local patch `cmake/patches/crmc-v2.2.1-musairs.patch`, resolved by CPM or an installed copy; support is Linux-only. Source-built and installed static CRMC need a Fortran compiler; installed shared CRMC does not. If an interrupted CRMC source cache leaves a broken directory under `.cache/cpm/crmc/`, remove it and configure again.
- **CPM source cache:** `.cache/cpm`; dependencies are cached there so later configures do not need the network.
- **CRMC runtime:** model data, `crmc.param` and cross-section tables are placed under `build/data/crmc/` and `share/MusAirS/data/crmc/` after installation. Before using CRMC or its tables, source the matching model environment script: `build/musairs-env-epos-lhc-r.sh` or `build/musairs-env-qgsjet-iii.sh` (installed: `<prefix>/share/MusAirS/musairs-env-*.sh`). The physics list and environment script must name the same model.

| Option | Default | Note |
| --- | --- | --- |
| `MUSAIRS_USE_CRMC` | `ON` | Linux only; `OFF` builds without CRMC, its tables, generator and CRMC tests |
| `MUSAIRS_BUILD_TESTING` | `OFF` | Builds `MusAirSTest` and, with CRMC, `MusAirSCRMCTest`; enables CTest |
| `MUSAIRS_WERROR` | `OFF` | Treats warnings as errors; **CI sets `ON`** |
| `MUSAIRS_FULL_UNITY_BUILD` / `MUSAIRS_UNITY_BUILD` | `OFF` / `OFF` | CI sets `FULL` `ON` (no batch-size limit); otherwise `UNITY` uses batch size 8 |
| `MUSAIRS_ENABLE_IPO` | `ON` | LTO/IPO for Release builds of MusAirS targets when the compiler supports it |
| `MUSAIRS_SHOW_EVEN_MORE_COMPILER_WARNINGS` | `OFF` | GCC `-Weffc++`, Clang `-Weverything`, MSVC `/Wall` |
| `MUSAIRS_CRMC_SILENCE_WARNINGS` | `ON` | Suppresses compiler diagnostics from source-built CRMC targets |
| `MUSAIRS_CRMC_STRICT_ENERGY_CHECK` | `OFF` | extra CRMC final-state energy diagnostics; CI has a job with this on |
| `MUSAIRS_SUPPRESS_HAD012_WITH_EPOS_LHC_R` | `ON` | suppresses Geant4 `had012` for physics lists containing EPOS.LHC-R |
| `MUSAIRS_SUPPRESS_HAD_QGSPARTICIPANTS_002` | `ON` | suppresses Geant4's noisy `HAD_QGSPARTICIPANTS_002` warning |
| `MUSAIRS_USE_SHARED_MSVC_RT` | `ON` | MSVC runtime selection; must match Mustard's value |
| `MUSAIRS_CRMC_HEPEVT_SIZE` | `10000` | HEPEVT capacity for a source-built CRMC |
| `CMAKE_INSTALL_PREFIX` | `<repo>/install` | Override explicitly when needed |

## Building

A normal configure/build is:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMUSAIRS_BUILD_TESTING=ON
cmake --build build -j                                # whole project
cmake --build build --target MusAirS                 # application only
cmake --build build --target MusAirSTest MusAirSCRMCTest
```

The directory name `build` is a convention; any build directory works. Use a throwaway tree under `tmp/` (for example `tmp/build-ci`) when you need a different configuration.

- Sources are globbed (`file(GLOB_RECURSE ...)` with `CONFIGURE_DEPENDS` for the application, generator and test sources), so a **new `.c++` file needs a re-configure** before the target sees it.
- The configure/build process writes generated files and caches into the source tree (for example `src/MusAirS/Version.h++`, `cmake/CPM.cmake`, and `.cache/cpm`), so the source checkout must be writable.
- The build tree mirrors the installed layout: `MusAirSCopyResources` copies `scripts/` to the build root and `data/` to `build/data/`; CRMC environment scripts, test wrappers, `build/data/crmc/` and `build/primary-cosmic-ray.root` are generated in the build tree.
- Because CRMC data and `crmc.param` contain absolute paths, rerun CMake and reinstall after moving a build or installation tree.
- Builds are heavy (ROOT/Geant4/Eigen/CRMC in the include graph): build narrow targets rather than everything, and never run two builds on the same tree concurrently.
- The default `MUSAIRS_WERROR=OFF` + `MUSAIRS_UNITY_BUILD=OFF` hides the two most common CI failures: new warnings and unity-build collisions between anonymous-namespace symbols. CI adds `-DMUSAIRS_FULL_UNITY_BUILD=ON -DMUSAIRS_WERROR=ON`; reproduce that in a throwaway `tmp/build-ci` tree.
- Never modify or commit `build/`, `install/`, `.cache/`. `tmp/` is a gitignored scratch area for logs and drafts (see ground rule 9) — fine to write, never to commit.

## Testing

Tests run through CTest. Configure with `MUSAIRS_BUILD_TESTING=ON`, build, and run:

```bash
ctest --test-dir build --output-on-failure
```

- `MusAirSTest` is the single application test binary. Subprograms live under `tests/MusAirS/Testing/<TestName>/<TestName>.h++` + `.c++`, derive from `Mustard::Application::Subprogram`, and implement `auto Main(int argc, char* argv[]) const -> int override`; the constructor passes the CLI-visible name and description:
  ```cpp
  TestPhysicsListConfigurator::TestPhysicsListConfigurator() :
      Subprogram{"TestPhysicsListConfigurator", "Test the common physics-list configuration."} {}
  ```
- With CRMC enabled, `MusAirSCRMCTest` is the second binary; its tests live under `tests/MusAirSCRMC/Testing/<TestName>/...` and register the same way.
- Registration is manual in `tests/MusAirS/Testing/MusAirSTest.c++` or `tests/MusAirSCRMC/Testing/MusAirSCRMCTest.c++` (`launcher.AddSubprogram<TestName>();`). CTest entries, timeouts and expected output are added manually in `tests/CMakeLists.txt`; most tests must print a line matching `checks passed` (`PASS_REGULAR_EXPRESSION`). Tests needing a CRMC runtime environment use the generated `musairs-test-with-env-*.sh` wrappers, exposed as `MUSAIRS_EPOSLHCR_TEST_ENV_WRAPPER` / `MUSAIRS_QGSJETIII_TEST_ENV_WRAPPER`; MPI tests follow the existing `MPIEXEC_EXECUTABLE` pattern in the same file.
- `MusAirS.Regression` runs `tests/run-tests.sh` against the built binary with the CRMC on/off setting, the build-tree environment scripts and a work directory. It expects CRMC log messages, physics-list names and run-completion lines; set `MUSAIRS_REGRESSION_JOBS` to cap its parallel cases.
- Run individual tests with, for example, `ctest --test-dir build -R MusAirS.TestPhysicsListConfigurator --output-on-failure`; `MusAirSTest`/`MusAirSCRMCTest` can also be invoked directly with a test name for debugging.

### Adding a test end to end

1. Create `tests/MusAirS/Testing/<TestName>/<TestName>.h++` and `.c++` (or under `tests/MusAirSCRMC/Testing/`) with license headers, deriving from `Mustard::Application::Subprogram`.
2. Register it in the appropriate test main (`MusAirSTest.c++` or `MusAirSCRMCTest.c++`) with `launcher.AddSubprogram<TestName>();`.
3. Add the `add_test(...)` entry and the matching timeout/environment/`PASS_REGULAR_EXPRESSION` properties in `tests/CMakeLists.txt`.
4. Re-configure so the new sources are globbed, build the test target, and run the new CTest case (plus any MPI or CRMC-environment variant).

## Generated files (do not edit)

| File | Source of truth |
| --- | --- |
| `src/MusAirS/Version.h++` | `src/MusAirS/Version.h++.in` + `MUSAIRS_VERSION_*` in `CMakeLists.txt` (`configure_file`) |
| `cmake/CPM.cmake` | downloaded by `cmake/MusAirSLookForPackage.cmake` (gitignored) |
| `data/crmc/*.csv` | generated by `MusAirSGenCRMCXSTable` (tracked; regenerate, do not hand-edit) |
| `build/musairs-env-epos-lhc-r.sh`, `build/musairs-env-qgsjet-iii.sh` | `cmake/templates/musairs-env.sh.in` + the model runtime modules |
| `build/data/crmc/crmc.param` | `cmake/templates/crmc.param.in` + `cmake/MusAirSCRMCRuntime.cmake` |
| `build/primary-cosmic-ray.root` | `scripts/create_primary_cosmic_ray.cxx`, `data/primary-cosmic-ray/*.csv` and `cmake/GeneratePrimaryCosmicRay.cmake` |
| `docs/doxygen/html/` | Doxygen run from `docs/doxygen/Doxyfile` (gitignored) |

Editing a generated file is always wrong: the next configure/build overwrites it. Change the generator or its input instead. `data/crmc/*.csv` and `data/primary-cosmic-ray/*.csv` are tracked inputs to the build, not build outputs; change them only by regenerating (use `MusAirSGenCRMCXSTable` for the CRMC tables).

## Coding conventions (the parts agents get wrong)

Normative document: [`STYLE.md`](STYLE.md). Formatting is enforced by `.clang-format` (LLVM base, 4 spaces, `ColumnLimit: 0`, `BreakBeforeBraces: Attach`, `PointerAlignment: Left`, `PackConstructorInitializers: Never`, custom `IncludeCategories`); run `clang-format -i <file>`.

- **This repository's style first:** never copy a third-party dependency's style into MusAirS code; follow [`STYLE.md`](STYLE.md). Mustard framework APIs keep their `Mustard::` names.
- **Extensions:** `.h++` headers, `.c++` sources, `.inl` template/inline implementations. Never `.hpp`/`.hh`/`.cpp`/`.cc`.
- **File layout:** copyright header → `#pragma once` (headers) → project headers → framework/third-party headers → standard library headers (sorted case-sensitively per `.clang-format`) → namespace → forward declarations → code. **`.inl` files must not `#include` anything.**
- **CMake variables:** CMake variable names are case-sensitive. Use `MUSAIRS_UPPER_SNAKE_CASE` for options, cache variables, project metadata and requirements, variables shared across files/directories, and exported/installed interfaces; use `musairs_snake_case` (no leading underscore) for temporary or helper variables local to one CMake file.
- **Naming:** `PascalCase` for namespaces, types, and *all* functions and methods (getters/setters included: `Name()`, not `GetName()`). Locals/constants `camelCase`; non-static members `f` + `PascalCase`; static members `fg` + `PascalCase`. No underscores except structured-binding placeholders (`_1`, `_2`). Booleans/flags take an adjective whenever possible; avoid leading `Is`/`Has`/`Can` prefixes, while `Has`/`Is` in the middle is acceptable when no clearer name exists (e.g. `ProjectileHasCrossSection`). Prefer non-plural names (`XyzList`, `XyzSet`); plural forms are allowed when clear and unambiguous, and `Ts`/`ADescriptions`-style `s` marks a template parameter pack.
- **Functions:** always `auto` with a trailing return type (`auto F() -> void`, `auto F() const -> int`); use `[[noreturn]]` where appropriate. Use `[[likely]]`/`[[unlikely]]` only for branches with known, strongly asymmetric likelihood; omit `[[unlikely]]` only for branches that unconditionally throw or end in an explicitly `[[noreturn]]` call (only the fatal-severity overloads of `Mustard::Geant4X::Exception` and `Mustard::Geant4X::MasterException`, for `FatalException` and `FatalErrorInArgument`, are `[[noreturn]]`; the runtime-severity overloads and `G4Exception` are not, even for fatal severities). Do not use `[[nodiscard]]` by default: add it only when discarding the return value would clearly be an API misuse.
- **Initialization:** use brace initialization `{}` for base classes, members, and locals; use parentheses only when braces cannot select the intended constructor (for example to bypass a `std::initializer_list` overload) or when `{}` causes `clang-format` to produce clearly wrong formatting (for example, a very short initializer forced onto its own line), and never use `=` in a constructor initializer list. Initialize base classes before members, initialize every member in the constructor initializer list in declaration order, and reserve in-class initializers for `constexpr` member constants. Prefer delegating constructors and `std::move()` for movable constructor parameters. For locals, use `auto` with `{}` when the initializer determines the type; write the explicit type (`T var{...}`) whenever the type is already known, including zero-initialization, and never repeat it as `auto var{T{...}}`; keep the variable and initializer on one line (for lambdas, keep the name and initializer on one line and wrap the body); and mark locals `const` when they are not modified after initialization. When the expected type is already known from context (function argument, assignment, return, or container element), initialize directly with a braced-init-list and omit the type; write the type only when the context does not supply it.
- **Namespaces:** one-line nested definitions (`namespace MusAirS::inline Action {`, `namespace MusAirSCRMC::EPOSLHCR::impl {`) with the closing comment; `inline` namespaces for organization/versioning. Never `using namespace` in a header; keep `using` at implementation or function scope. An anonymous namespace is **not** a unity-build isolation boundary: files merged into one unity translation unit share its unnamed namespace, so do not rely on anonymity to avoid name collisions among production helpers/constants/objects; keep their names unique or group related helpers in a nested named namespace. Test-only free functions and helper types belong in a named namespace nested inside the anonymous namespace (for example `namespace { namespace TestFooSection { ... } }`), or in a test class's private static members.
- **Never qualify a name with an `inline` namespace** (`Action`, `Generator`, `Messenger`, `Physics` under `MusAirS`, and framework inline namespaces such as `Mustard::Geant4X::Management`): members belong to the enclosing namespace, so write `SteppingAction`, `Mustard::Geant4X::Exception`, not `Action::SteppingAction`, `Mustard::Geant4X::Management::Exception`. Qualify only to disambiguate a nearer namespace that hides the name, e.g. `Description::Atmosphere` inside `MusAirS::Detector::Definition`. See [`STYLE.md`](STYLE.md) → Namespace Conventions → Qualification.
- **Classes:** declaration order is nested types → constructors → destructor → member functions → protected members → private members; member variables/constants come last, in `private`/`protected`, and member ordering stays logical (group related functions and data, order by relationship rather than type). Do not write special members you don't need. Do not overuse `final`: use it only when required by a framework (e.g. CRTP) or when preventing derivation is a deliberate design requirement.
- **Member definitions:** define member functions in `.c++` and `.inl` files in the same order as they are declared in the class; keep both the declaration order and the definition order logical.
- **Members over globals:** environment access goes through `Mustard::Env` singletons (e.g. `MPIEnv::Instance()`), not ad-hoc statics. Detector descriptions use Mustard's `DescriptionBase`/`DescriptionWithCacheBase` singleton patterns.
- **Avoid globals:** do not declare namespace-scope variables or constants, including anonymous-namespace/internal-linkage ones; unity build makes them shared. Prefer function-local `constexpr`, local lambdas, or private `static constexpr` class members. Use a global only when no local/class form is possible, and document why.
- **Avoid free functions:** a source-file-local, anonymous-namespace, or internal-linkage free function is still visible under unity build. Prefer a local lambda, a private static member function, or a named helper in an appropriate namespace. Test-only helper free functions go in a named namespace nested inside the anonymous namespace (for example `namespace { namespace TestFooSection { ... } }`) or a test class's private static members. Use a free function only when none of those fits.
- **Separate data from functions:** put a `private:` or `protected:` line between the class member-function group and the member-data group even when both groups have the same access; the access label marks the data boundary rather than changing access.
- **Aggregate structs:** a simple public data-only struct uses camelCase data members without the `f` prefix; reserve `f`/`fg` for non-public class members and static class members.
- **Bit flags:** an `enum struct` used as a bit mask has an underlying type of at least `std::uint16_t`; convert with `muc::to_underlying()` instead of spelling the underlying type in every cast.
- **American English:** use American spelling in code, comments, messages and docs (`behavior`, `normalization`, `serialization`, `labeled`, `center`, ...), not British spelling.
- **Plain wording:** name Geant4 defaults `Geant4` or `G4` (not `stock`), and write `check`/`verify` for validation (not `audit` as a generic label).
- **Conversions and ownership:** C++-style casts only; prefer `static_cast`, avoid `reinterpret_cast` (`std::bit_cast` instead) and `const_cast`. Smart pointers (`std::unique_ptr`, `std::shared_ptr`, `Mustard::Arc`) for ownership, `gsl::not_null` for non-nullable pointers, references when ownership is not transferred.
- **Strings:** `G4String` can be direct-initialized from `std::string_view`; write `G4String{view}` rather than `G4String{std::string{view}}` when direct construction is valid.
- **Modern C++20:** concepts/`requires` for template constraints, structured bindings.
- **Pointers and ranges:** avoid `auto*`; use an explicit pointer type or `auto` where appropriate. Use `auto&&` in range-based `for`; for read-only traversal, apply `std::as_const` to the range instead of declaring the element `const auto&`.
- **Container sizes:** use `ssize` (or `std::ssize` when ADL is not available) for size comparisons and indexed loops instead of `static_cast<std::size_t>` or `.size()`; prefer `int` or `gsl::index` counters unless `std::size_t` has a clear reason.
- **Errors:** use the existing reporting facilities instead of inventing another style: `Mustard::Throw<exception_type>()` for exceptions, `(Master)PrintInfo`/`PrintWarning`/`PrintError` for diagnostics, and GSL `Expects`/`Ensures` for preconditions and postconditions. Geant4 extensions report through `Mustard::Geant4X::Exception`/`MasterException`; see the next bullets. Follow [`STYLE.md`](STYLE.md) → Error Handling for message and assertion conventions.
- **G4Exception:** Geant4 extensions use `Mustard::Geant4X::Exception<Severity>` (or `Mustard::Geant4X::MasterException<Severity>` when the report should be issued only by the master process); do not use `G4Exception` in ordinary MusAirS code. The fatal-severity overloads of `Mustard::Geant4X::Exception` and `Mustard::Geant4X::MasterException` (`FatalException` and `FatalErrorInArgument`) are `[[noreturn]]`: they flush output, restore the default `SIGABRT` disposition, report through `G4Exception`, and terminate by `SIGABRT`, avoiding the configured SIGABRT stack-trace handler; `MasterException` reports only on the master process, and each calling process terminates. Every rank must call a fatal `MasterException` for all processes to terminate. Do not write fallthrough returns, null checks, or other guards that assume they can return. The runtime-severity overloads are not declared `[[noreturn]]` because non-fatal severities return; a fatal severity passed at runtime follows the same terminating path. Use the template-severity form when the severity is fixed and the runtime-severity overload only when it varies at runtime.
- **Exception codes:** every `Geant4X::Exception`/`MasterException` call passes a stable code as its first argument (or its second argument for the runtime-severity overload). In this repository the format is `MusAirS.<ClassOrModule>.<Description>`, for example `MusAirS.Atmosphere.InvalidNSlice` or `MusAirS.HadronPhysics.InvalidTransitionBounds`: the application, the class or module that raises the error, then a short CamelCase description. Keep the code unchanged when the message wording changes, and reuse the same code for sites that report the same condition. Do not repeat the source or class name in the message; the helper reports the source location automatically.
- **Exceptions (throw):** MusAirS is offline software, not an online service; an uncaught exception that terminates the run with a message is acceptable. Catch an exception only where it can be resolved locally; otherwise do not catch it. See [`STYLE.md`](STYLE.md) → Error Handling for details.

## License headers

All C++ source files under `src/` and `tests/` start with this exact header (no year change, no extra blank line before `#pragma once`):

```cpp
// -*- C++ -*-
//
// Copyright 2024-2026  Shihan Zhao
//
// This file is part of MusAirS, an air shower simulation tool.
//
// MusAirS is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version.
//
// MusAirS is distributed in the hope that it will be useful, but WITHOUT ANY
// WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR
// A PARTICULAR PURPOSE. See the GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with
// MusAirS. If not, see <https://www.gnu.org/licenses/>.

```

MusAirS CMake files use the same text in `#` comments. The project is **GPL-3.0-or-later** (`COPYING`). Do not paste code from incompatibly licensed sources; if an algorithm follows a paper or another library, say so in a comment.

## Before you hand work back

- [ ] `clang-format -i` run on every file you touched.
- [ ] Narrowest relevant build passes (`cmake --build build --target MusAirS`, `MusAirSTest`, `MusAirSCRMCTest`, or the affected library), with no new warnings.
- [ ] Affected test(s) run through CTest; for CI-equivalent confidence, also build with `-DMUSAIRS_FULL_UNITY_BUILD=ON -DMUSAIRS_WERROR=ON`.
- [ ] New test wired up end to end (registration + `tests/CMakeLists.txt` CTest entry + re-configure), or a new `.c++` picked up by a re-configure.
- [ ] Generated files untouched; no stray `build/`, `install/`, `.cache/`, `_deps/`, `tmp/` contents or `*.root` artifacts staged.
- [ ] If `AGENTS.md` itself changed, the portability rules in [Maintaining this document](#maintaining-this-document) were checked.
- [ ] Report says what changed, which commands ran, and what the results were — with no git operations performed.

## Maintaining this document

`AGENTS.md` is the canonical agent instruction for MusAirS. Tool-specific files are thin pointers or absent; do not add a second copy of these rules.

**Do not couple this document to the local environment.** When updating it:

- Use paths relative to the repository root. Never write absolute host paths, usernames, hostnames, or machine-specific mount points.
- State **minimum supported** versions and requirements, not the versions installed on the machine where you are editing. Write "ROOT ≥ 6.36 must be discoverable", not a concrete installation directory and version.
- Do not describe a particular build tree as ready, configured, or reusable. If a build tree matters, refer to it generically (`<build-dir>`, `build/` as a convention) and say what must be true of it.
- Do not encode dates, branch names, current migration status, temporary workarounds, or "right now the tree is ..." state. Put transient notes under `tmp/` instead.
- Prefer commands and layouts that work on any supported machine. If a fact is inherently machine-dependent, phrase it as a requirement or a placeholder, not as an observation.
- Verify every technical claim against tracked files — `CMakeLists.txt`, `cmake/`, `src/`, `tests/`, `scripts/`, `.github/workflows/`, `README.md`, `STYLE.md` — not against your shell history or the local build tree.

Changing this document's structure or normative rules is itself a structural change: ask first, keep the headings stable so existing links and agent references keep working, and re-read the affected sections when the build, test, or dependency layout changes.
