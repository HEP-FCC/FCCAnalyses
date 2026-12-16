"""Exercise the installed Higgs tutorial with a small input sample.

Set HIGGS_TUTORIAL_FIXTURE_BASE_URL to the HTTPS directory containing
events.root (EDM4hep with an event that reaches flavour inference) and
fccee_flavtagging_edm4hep_wc_v1.{json,onnx}.
"""

import argparse
import os
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

import ROOT


SIGNAL = "wzp8_ee_mumuH_Hbb_ecm240"
SAMPLES = (SIGNAL, "p8_ee_ZZ_mumubb_ecm240", "p8_ee_WW_mumu_ecm240")
MODEL = "fccee_flavtagging_edm4hep_wc_v1"
MODEL_FILES = (f"models/{MODEL}.json", f"models/{MODEL}.onnx")


def download_fixture(base_url: str, work: Path) -> None:
    (work / "models").mkdir()
    for path in ("events.root", *MODEL_FILES):
        destination = work / path
        subprocess.run(
            [
                "curl", "--fail", "--silent", "--show-error", "--location",
                "--retry", "2", "--output", str(destination),
                "--url", f"{base_url.rstrip('/')}/{destination.name}",
            ],
            check=True,
        )


def check_root(path: Path, key: str, *, branches: tuple[str, ...] = ()) -> None:
    if not path.is_file():
        raise RuntimeError(f"Missing ROOT output: {path}")
    with ROOT.TFile.Open(str(path), "READ") as root_file:
        obj = root_file.Get(key)
        if not obj:
            raise RuntimeError(f"{path}: missing {key}")
        if obj.GetEntries() == 0:
            raise RuntimeError(f"{path}: {key} has no entries")
        missing = [name for name in branches if not obj.GetBranch(name)]
        if missing:
            raise RuntimeError(f"{path}: missing branches {missing}")


def check_pdf(path: Path) -> None:
    if not path.is_file() or path.stat().st_size == 0:
        raise RuntimeError(f"Missing or empty PDF: {path}")


def smoke_test(tutorial: Path, work: Path) -> None:
    def run(command: str, script: str, *options: str) -> None:
        subprocess.run(
            ["fccanalysis", command, str(tutorial / script), *options],
            cwd=work,
            check=True,
        )

    # Exercise sample discovery and plotting with the tutorial's configured
    # process names. The same tiny signal fixture is sufficient for all three.
    for sample in SAMPLES:
        sample_dir = work / "inputs" / sample
        sample_dir.mkdir(parents=True)
        (sample_dir / "events.root").symlink_to(work / "events.root")

    run("run", "histmaker_recoil.py", "--no-progress-bar", "--ncpus", "1")
    check_root(work / "outputs/recoil" / f"{SIGNAL}.root", "m_recoil_zmumu")
    run("plots", "plots_recoil.py")
    check_pdf(work / "outputs/plots/recoil/m_recoil_zmumu.pdf")

    run("run", "treemaker_flavor.py", "--no-progress-bar")
    stage1 = work / "outputs/flavor/stage1" / SIGNAL / f"{SIGNAL}-chunk-0.root"
    # Writing scoresum_B for an event requires evaluating the flavour tagger.
    check_root(stage1, "events", branches=("m_recoil_zmumu", "scoresum_B"))

    run("final", "selection_flavor.py")
    stage2 = work / "outputs/flavor/stage2" / f"{SIGNAL}_sel0_baseline_histo.root"
    check_root(stage2, "scoresum_B")
    run("plots", "plots_flavor.py")
    check_pdf(work / "outputs/plots/flavor/sel4_btag/scoresum_B_ZH.pdf")
    print("Higgs tutorial smoke test passed.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tutorial", type=Path, help="installed tutorial directory")
    args = parser.parse_args()
    tutorial = args.tutorial.resolve(strict=True)
    base_url = os.environ.get("HIGGS_TUTORIAL_FIXTURE_BASE_URL")
    if not base_url:
        parser.error("set HIGGS_TUTORIAL_FIXTURE_BASE_URL")
    with TemporaryDirectory(prefix="fcc-higgs-smoke-") as tmp:
        work = Path(tmp).resolve()
        download_fixture(base_url, work)
        smoke_test(tutorial, work)
