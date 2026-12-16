# Analyzer library reorganisation: plan, decisions and handoff

This page records why and how the analyzer library was reorganised on the
`dev` branch, the decisions taken along the way, and what is left to do. The
per-symbol record of what moved where is in [`analyzer-reorganisation.yaml`](analyzer-reorganisation.yaml),
with a readable version in [`analyzer-reorganisation.md`](analyzer-reorganisation.md).

## Motivation

A review of the library at v0.14.0 found:

- a flat `analyzers/dataframe/` directory without structure;
- catch-all modules (`myUtils` with about 2300 lines, `Analysis_FCChh` with
  about 3600 lines);
- helpers and physical constants duplicated across modules;
- three add-on libraries in `addons/` with a two-way coupling to the core
  library;
- a copy-pasted EDM4hep compatibility shim in three headers.

## Goals and scope

- **Clean break.** Old names are not kept; every move or removal is recorded
  in the migration map, and `python/migrate_analysis.py` rewrites user code.
- **The directory mirrors the namespace.** The namespace `FCCAnalyses::A::B` is
  declared in `analyzers/FCCAnalyses/A/B.h`, with its source next to it.
  Headers are installed as `include/FCCAnalyses/A/B.h`.
- **Move and deduplicate only.** Functions keep their names; a common naming
  convention is left for later.
- **One library.** The add-ons are folded into `libFCCAnalyses`; ONNX, Acts and
  DD4hep stay behind the `WITH_ONNX`, `WITH_ACTS` and `WITH_DD4HEP` options.
- **Out of scope:** the PodioSource API (its files moved, the API did not),
  the FCC-hh analyzers (parked unchanged in `analyzers/FCChh/`), and the bug and
  thread-safety fixes found in the review.

## Layout

| Path | Content |
|---|---|
| `analyzers/CMakeLists.txt`, `analyzers/LinkDef.h`, `analyzers/dummyLoader.{h,cc}` | build, dictionary and loader of `libFCCAnalyses` |
| `analyzers/FCCAnalyses/Core/` | `FCCAnalyses::Core`: `Types`, `Constants`, `Logger`, `Kinematics`, `Utils`, `MCParticle`, `ReconstructedParticle`, `ReconstructedParticle2MC` |
| `analyzers/FCCAnalyses/Vertexing.h`, `Vertexing/` | `Vertexing` with `FitterSimple`, `FinderLCFIPlus`, `FitterActs`, `FinderActs` |
| `analyzers/FCCAnalyses/Jets/` | `Jets::Clustering`, `Jets::Constituents`, `Jets::Tagging`, `Jets::Flavour`; private FastJet plugins in `Jets/FastJet/` |
| `analyzers/FCCAnalyses/ML/` | `ML::Weaver`, `ML::ONNXRuntime`, `ML::WeaverInterface`, `ML::tmva_helper_xgb` |
| `analyzers/FCCAnalyses/{Tracks,HeavyFlavour,EventShape,EventFilter,Smearing,CaloNtupleizer}.h` | the remaining domains |
| `analyzers/FCCAnalyses/PodioSource/` | data-source analyzers, file move only |
| `analyzers/FCCAnalyses/*/python/` | Python helpers, imported as `analyzers.Jets.…` and `analyzers.ML.…` |
| `analyzers/FCChh/` | parked FCC-hh analyzers |

**Layering rule:** Core depends only on external packages (ROOT, EDM4hep,
podio). Other modules may use Core; Core never uses another module. Check:
`grep -rn '#include "FCCAnalyses/' analyzers/FCCAnalyses/Core | grep -v '"FCCAnalyses/Core/'`
prints nothing.

## Steps on `dev`

| Commit | Step |
|---|---|
| `d8f3fe381` | 1. Tools to compare example outputs between builds (`tests/scripts/compare_outputs.py`, `regression_outputs.sh`) |
| `bbc0d5736` | 2. Files moved to their final paths, add-ons folded into the library, EDM4hep shim removed; namespaces unchanged |
| `3298f0bd9` | 3. Namespaces renamed to match the paths; `using namespace FCCAnalyses::Core;` added to the runners |
| `befd2cdff` | 4. `myUtils` and `myFinalSel` split into the domain modules; `HeavyFlavour` added |
| `23acc5c6b` | 5. Output-neutral deduplication: `Core/Kinematics.h`, `Core/Constants.h`, shared Bz computation |
| `65b9a4950` | 6. Migration map, generated guide, `migrate_analysis.py` and `check_migration_map.py` |

## Decisions

| Topic | Decision | Reason |
|---|---|---|
| Compatibility | Clean break, no aliases for old names | A shim would keep the old structure alive; the migration map and script cover users |
| Core | `Core` holds the basics plus MC and reco particles | They are what every analysis uses; the using-directive keeps them callable unqualified |
| Reco particle ↔ track | Merged into `Core::ReconstructedParticle` | Track relations are a property of the reco particle |
| Reco particle ↔ MC | Kept as its own module `Core::ReconstructedParticle2MC` | MC links are fundamentally different from track relations |
| Track module | Named `Tracks`, not `Track` | Delphes defines a global `::Track` class, which makes `Track::…` ambiguous in RDataFrame strings |
| Weaver inference | `WeaverUtils` → `ML::Weaver`, separate from `Jets::Flavour` | Different implementations of the same tool (single-threaded vs slot-based) stay in separate namespaces |
| FastJet plugins | No `Jets::FastJet` namespace; `ExternalRecombiner` in `Jets::Clustering`, `ValenciaPlugin` keeps `fastjet::contrib`; headers not installed | They are implementation details of `Jets::Clustering`, without public analyzers |
| `myFinalSel` | Merged into the single `HeavyFlavour` module | No reason for a sub-namespace with one user |
| `FCCAnalysesComposite` (v1) | Removed together with all functions using it | Unused in examples, tests and Python |
| Unlisted `myUtils` functions | `get_RP_atVertex` → `Vertexing`; `get_pseudotrack`, `get_truetrack`, `build_truerho` → `HeavyFlavour` | Placed by what they operate on and who uses them |
| New overloads | `get_p(rp)` and `get_mass/px/py/pz(RVec<RVec<rp>>, int)` join the existing `Core::ReconstructedParticle` functions | Avoids renaming; code passing `get_p` as a function pointer must pick an overload (`Jets/Constituents.cc` uses a `static_cast`) |
| `jets_TwoHemispheres` | Stays in `EventShape` | It builds pseudo-jets from thrust hemispheres, which is event-shape logic |
| Persisted classes | No `#pragma read` rename rules for `VertexingUtils::FCCAnalysesVertex/V0` | RDataFrame cannot use them, and type aliases gave wrong values; old stage-1 files with these classes must be regenerated |
| Deduplication | Only where results stay bit-identical | Keeps the reorganisation free of physics changes; differing values go to a follow-up |
| EDM4hep | Minimum version 0.99.2, checked explicitly | Oldest version in the CI stacks; `find_package` version matching would reject 1.x |
| FastJet and Delphes | `libFCCAnalyses` links FastJet before Delphes and uses `-Wl,--disable-new-dtags`; the `libFastJet` preload is gone | Delphes bundles its own FastJet symbols (see commit 5466348ad) |
| Branch workflow | Reorganisation committed on `dev` in HEP-FCC/FCCAnalyses; follow-ups as PRs into `dev` | Keeps `master` stable until the new layout is complete |

## Verification

After every step:

- the build with the CI options (`WITH_ONNX`, `WITH_DD4HEP` and
  `WITH_PODIO_DATASOURCE` on, `WITH_ACTS` off) gave no warnings;
- all `ctest` tests passed (57 at the end);
- the outputs of 11 examples, produced with `tests/scripts/regression_outputs.sh`,
  were bit-identical to v0.14.0 when compared with
  `tests/scripts/compare_outputs.py` (`--rename FCCAnalyses::VertexingUtils::=FCCAnalyses::Vertexing::`
  maps the class names in the V0 output).

In addition:

- every qualified analyzer name used in the example scripts resolves in the new
  library, and the example C++ headers compile against it;
- `migrate_analysis.py` applied to the v0.14.0 examples gives the same result as
  the hand-migrated examples (apart from harmless extra includes and
  `Core::Vec_*` spellings), and the migrated Bc2TauNu, weaver and
  jet-constituent examples give bit-identical outputs;
- `check_migration_map.py` (ctest `migration_map`) passes and fails on a
  deliberately broken map.

**Not verified yet:** the build with `WITH_ACTS=ON`, the FastJet/Delphes symbol
order on an LCG stack, and the Doxygen build. The flavour examples could not
be used for regression checks (see below).

## Follow-ups

- Unify particle masses on PDG values: `Jets/Constituents.cc`, `Smearing.cc`
  and `Vertexing/FinderLCFIPlus.cc` use shorter values than
  `Core/ReconstructedParticle2MC.cc`; then move them to `Core/Constants.h`.
- Use the exact Bz conversion factor instead of `0.2998` in
  `Core::ReconstructedParticle::get_trackMom`.
- Deduplicate `isPrimaryVtx` (file-local in `Vertexing.cc` and
  `HeavyFlavour.cc`), e.g. as a public `Vertexing::isPrimaryVtx`.
- Turn `analyzers/FCChh/` into its own library under `FCCAnalyses::FCChh`.
- Remove the remaining EDM4hep compatibility blocks (`CovMatrix6f` in
  `Vertexing`, `bit_utils` checks).
- Bugs and thread-safety issues from the review, e.g. `SetVariable` index in
  `EventShape`, `exit()` in `Smearing`, shared state in `Smearing`,
  `Jets::Tagging`, the minimisers, `ML::Weaver` and `EventFilter`.

## Problems found on master

- The flavour examples use pre-EDM4hep-1 branches (`MCRecoAssociations0/1`) and
  fail on the current test samples; on older samples they select no events.
- The FCC-hh ggHH example fails, while its ctest test passes; the vbf_hww
  example calls `AnalysisFCChh` functions that do not exist.
- `examples/FCCee/vertex/reproducer.cc` uses the removed `podio/EventStore.h`;
  `examples/FCCee/vertex/analysis_acts.py` uses a non-existent `VertexingACTS`
  namespace.
- `Core::ReconstructedParticle::Bz` returns the value of the last charged
  particle, while its documentation says the first.

## Using the migration tools

```sh
# show the changes for an analysis, then apply them
python python/migrate_analysis.py my_analysis/
python python/migrate_analysis.py -i my_analysis/

# regenerate the guide after editing the map, and check the map
python doc/analyzer-reorganisation/generate_md.py doc/analyzer-reorganisation/analyzer-reorganisation.yaml > doc/analyzer-reorganisation/analyzer-reorganisation.md
python tests/scripts/check_migration_map.py
```

Standalone scripts which load `libFCCAnalyses` themselves must call
`ROOT.dummyLoader` before declaring `using namespace FCCAnalyses::Core;`; the
analysis runners already do so.
