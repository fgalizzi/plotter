// Batch version of TEfficiency_plot: draws the TEfficiency of one run and
// saves it as <canvas_name>Run_<run>.pdf. All other settings (file, titles,
// ranges, legend...) are the ones at the top of TEfficiency_plot.cpp.
//
// Usage: root -l -b -q 'Utils/TEfficiency_plot_loop.cpp(12345)'
#include "../TEfficiency_plot.cpp"

// Name of the TEfficiency inside root_file, %d is replaced by the run number
TString teff_name_pattern = "Run_%d/he_efficiency_nofit;1";

void TEfficiency_plot_loop(int run){
  gROOT->SetBatch(kTRUE);

  TString run_name = TString::Format("Run_%d", run);
  TCanvas* gc = plot_efficiency(TString::Format(teff_name_pattern.Data(), run),
                                canvas_name + run_name);
  if (gc) gc->SaveAs(canvas_name + run_name + ".pdf");
}
