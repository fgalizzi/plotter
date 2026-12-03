#include "TFile.h"
#include "TCanvas.h"
#include "TEfficiency.h"
#include "PlotterUtils.hpp"

TString root_file   =  "";
TString teff_name   =  "";
TString canvas_name = "";

// --- Histo Title --------------------------------------------------
TString h_total_title  = "";
TString h_passed_title = "";
// --- Axis title ---------------------------------------------------
TString title_x = "";
TString histo_title_y = "Counts";
TString eff_title_y = "Efficiency";
// --- Axis range ---------------------------------------------------
// If (low==0 and up==0) it will set it automatically
// bool use_custom_topFrame = 1;
double x_axis_low = 0.;
double x_axis_up  = 0.;
double y_axis_low = 0.;
double y_axis_up  = 0.;
double min_y = 1.; // If using log_y, set it > 0
// --- Log scale and grid -------------------------------------------
bool log_x  = false;
bool log_y  = false;
bool hgrid_h = 0;
bool hgrid_v = 1;
// --- Graph settings -----------------------------------------------
// NB: "hist" remove the fit, if any
std::string draw_option = "h"; // only marker and errors "E", simple histo and errors "hist E"
int h_line_width = 1; // Line width of the TH1(s)
float fill_alpha = 1.; // Opacity of filling color
bool show_marker  = 1;
double marker_size  = 1.;
double marker_alpha = 1.;
// --- Legend settings ----------------------------------------------
int legend_ncolumns = 1;
float legend_fill_alpha = 1.0; // Fill alpha of the legend
float legend_marker_size = 1.5;
float margin = 0.17;
const char* entry_opt = "p"; // Options for the legend entries
// Legend position: "auto" puts it in the frame corner covering the fewest
// data points and prints the coordinates to pin it; "tr", "tl", "tc", "br",
// "bl", "bc" force a corner; "manual" uses legend_x1..legend_y2 below.
// The box size follows the entries; the text size is never changed.
std::string legend_pos = "auto";
double legend_x1 = 0.63;
double legend_y1 = 0.70;
double legend_x2 = legend_x1+0.27;
double legend_y2 = legend_y1+0.20;


// Draw teff_name from root_file in two pads; returns the canvas.
// Also used by Utils/TEfficiency_plot_loop.cpp.
TCanvas* plot_efficiency(const TString& teff_name, const TString& canvas_name){
  SetMyStyle();
  
  font = 133;
  title_font_size = 45;
  label_font_size = 42;
  title_offset_x = 0.8;
  label_offset_x = 0.01;
  label_offset_y = 0.01;
  title_offset_y = 1.7;
  
  std::vector<Int_t> color_list = set_palette("", 2); 
  double x_min = 1e100;
  double x_max = -1e100;
  double y_min = 1.e100;
  double y_max = -1.e100;
  
  TFile* input_file = TFile::Open(root_file);
  if (!input_file || input_file->IsZombie()) {
    std::cout << "Error opening file: " << root_file << std::endl;
    return nullptr;
  }
  TEfficiency* teff = nullptr;
  input_file->GetObject(teff_name, teff);
  if (!teff) {
    std::cout << "Error: TEfficiency object " << teff_name << " not found in file " << root_file << std::endl;
    input_file->Close();
    return nullptr;
  }

  TH1D* h_total = (TH1D*)teff->GetTotalHistogram();
  h_total->SetTitle(h_total_title);
  make_histo_cute(h_total,  h_line_width, color_list[2], fill_alpha, show_marker, marker_size, marker_alpha);
  h_total->SetLineColor(kBlack);
  TH1D* h_passed = (TH1D*)teff->GetPassedHistogram();
  h_passed->SetTitle(h_passed_title);
  make_histo_cute(h_passed, h_line_width, color_list[1], fill_alpha, show_marker, marker_size, marker_alpha);
  h_passed->SetLineColor(kBlack);

  const double top_margin = canvas_top_margin*0.6;
  TCanvas* gc = make_canvas(canvas_name, top_margin);
  TPad *topPad = new TPad("topPad", "", 0.005, 0.3, 0.995, 0.995);
  TPad *bottomPad = new TPad("bottomPad", "", 0.005, 0.005, 0.995, 0.3);
  topPad->SetTopMargin(top_margin);
  topPad->SetLeftMargin(canvas_left_margin*1.1);
  topPad->SetRightMargin(canvas_right_margin);
  topPad->SetBottomMargin(0.012);
  bottomPad->SetTopMargin(0.022);
  bottomPad->SetLeftMargin(canvas_left_margin*1.1);
  bottomPad->SetRightMargin(canvas_right_margin);
  bottomPad->SetBottomMargin(0.32);
  topPad->Draw();
  bottomPad->Draw();
  
  topPad->cd();
  TH1* topFrame;
  if (x_min > h_total->GetXaxis()->GetXmin()) x_min = h_total->GetXaxis()->GetXmin();
  if (x_max < h_total->GetXaxis()->GetXmax()) x_max = h_total->GetXaxis()->GetXmax();
  // Counts start from 0 (min_y on log scale) so h_passed is not hidden below the frame
  y_min = log_y ? min_y : 0.;
  if (y_max < h_total->GetMaximum()) y_max = h_total->GetMaximum()*1.05;
  if (x_axis_low!=0. || x_axis_up!=0.) {
    x_min = x_axis_low;
    x_max = x_axis_up;
  }
  if (y_axis_low!=0. || y_axis_up!=0.) {
    y_min = y_axis_low;
    y_max = y_axis_up;
  }
  topFrame = topPad->DrawFrame(x_min, y_min, x_max, y_max);
  style_xy_axes(topFrame->GetXaxis(), topFrame->GetYaxis(), "", histo_title_y);
  // x axis is shown only on the bottom pad
  topFrame->GetXaxis()->SetTitleSize(0);
  topFrame->GetXaxis()->SetLabelSize(0);
  topFrame->GetXaxis()->SetTickLength(0.01);
  topPad->SetLogy(log_y); topPad->SetLogx(log_x);
  topPad->SetGrid(hgrid_v, hgrid_h);
  // remove tick from the upper boarder
  topPad->SetTickx(0);
  
  
  h_total->Draw("hist same");
  h_passed->Draw("hist same");
  auto legend = build_legendh(topPad, entry_opt, legend_marker_size,
                              legend_x1, legend_y1, legend_x2, legend_y2,
                              legend_ncolumns, margin, legend_fill_alpha);
  legend->SetTextFont(font); legend->SetTextSize(label_font_size);
  place_legend(legend, topPad, legend_pos);
  legend->Draw();
  topPad->RedrawAxis();

  bottomPad->cd();
  TH1* bottomFrame;
  // same x range as the top pad
  bottomFrame = bottomPad->DrawFrame(x_min, -0.1, x_max, 1.05);
  style_xy_axes(bottomFrame->GetXaxis(), bottomFrame->GetYaxis(), title_x, eff_title_y);
  bottomPad->SetLogy(log_y); bottomPad->SetLogx(log_x);
  bottomPad->SetGrid(hgrid_v, hgrid_h);
  bottomFrame->SetNdivisions(505, "y");
  teff->Draw("same");

  return gc;
}

void TEfficiency_plot(){
  plot_efficiency(teff_name, canvas_name);
}
