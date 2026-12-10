# VarDet_Evaluation_AntiCoincidence

Run the analysis with a linear ADC-to-energy calibration:

```sh
./analysis <Detector_name> <path/to/run/> <output.root> <p0> <p1>
```

The calibration is `energy = p0 + p1 * adc`; `p1` must be positive. The output
ROOT file contains the original ADC spectra under `raw/` and Monte-Carlo-rebinned
energy spectra under `calib/`. The calibrated version of `h_raw` is named `h_ce`;
the other calibrated histograms use their raw histogram name with `_ce` appended.