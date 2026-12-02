#include "TFile.h"
#include "TCanvas.h"
#include "TEfficiency.h"
#include "PlotterUtils.hpp"

TString root_file   =  "";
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
double x_axis_low = -.24;
double x_axis_up  = 10.24;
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
double marker_alpha = 1.;
// --- Legend settings ----------------------------------------------
int legend_ncolumns = 1;
float legend_fill_alpha = 1.0; // Fill alpha of the legend
float legend_marker_size = 1.5;
float margin = 0.17;
const char* entry_opt = "p"; // Options for the legend entries
double legend_x1 = 0.63;
double legend_y1 = 0.70;
double legend_x2 = legend_x1+0.27;
double legend_y2 = legend_y1+0.20;


void TEfficiency_plot_loop(int run){
  // set batch mode
  gROOT->SetBatch(kTRUE);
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
    return;
  }
  TEfficiency* teff = nullptr;
  TString run_str = std::to_string(run);
  TString teff_name   =  "Run_"+run_str+"/he_efficiency_nofit;1";
  input_file->GetObject(teff_name, teff);
  if (!teff) {
    std::cout << "Error: TEfficiency object " << teff_name << " not found in file " << root_file << std::endl;
    input_file->Close();
    return;
  }

  TH1D* h_total = (TH1D*)teff->GetTotalHistogram();
  h_total->SetTitle(h_total_title);
  make_histo_cute(h_total,  h_line_width, color_list[2], fill_alpha, show_marker, marker_alpha);
  h_total->SetLineColor(kBlack);
  TH1D* h_passed = (TH1D*)teff->GetPassedHistogram();
  h_passed->SetTitle(h_passed_title);
  make_histo_cute(h_passed, h_line_width, color_list[1], fill_alpha, show_marker, marker_alpha);
  h_passed->SetLineColor(kBlack);

  TString canvas_nameh = canvas_name + "Run_" + run_str;
  TCanvas* gc = new TCanvas(canvas_nameh, canvas_nameh, 0, 0, canvas_width, canvas_height);
  canvas_top_margin *= 0.6;
  gc->SetTopMargin(canvas_top_margin);   gc->SetBottomMargin(canvas_bottom_margin);
  gc->SetLeftMargin(canvas_left_margin); gc->SetRightMargin(canvas_right_margin);
  TPad *topPad = new TPad("topPad", "", 0.005, 0.3, 0.995, 0.995);
  TPad *bottomPad = new TPad("bottomPad", "", 0.005, 0.005, 0.995, 0.3);
  topPad->SetTopMargin(canvas_top_margin);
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
  if (y_min > h_total->GetMinimum()) y_min = h_total->GetMinimum();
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
  topFrame->GetXaxis()->CenterTitle();                  topFrame->GetYaxis()->CenterTitle();
  topFrame->GetXaxis()->SetTitle("");                   topFrame->GetYaxis()->SetTitle(histo_title_y);
  topFrame->GetXaxis()->SetTitleFont(font);             topFrame->GetYaxis()->SetTitleFont(font);
  topFrame->GetXaxis()->SetTitleSize(0);                topFrame->GetYaxis()->SetTitleSize(title_font_size);
  topFrame->GetXaxis()->SetTitleOffset(title_offset_x); topFrame->GetYaxis()->SetTitleOffset(title_offset_y);
  topFrame->GetXaxis()->SetLabelFont(font);             topFrame->GetYaxis()->SetLabelFont(font);
  topFrame->GetXaxis()->SetLabelSize(0);                topFrame->GetYaxis()->SetLabelSize(label_font_size);
  topFrame->GetXaxis()->SetLabelOffset(label_offset_x); topFrame->GetYaxis()->SetLabelOffset(label_offset_y);
  topFrame->GetXaxis()->SetTickLength(0.01);            topFrame->GetYaxis()->SetTickLength(0.02);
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
  auto entries = legend->GetListOfPrimitives();
  auto entry = static_cast<TLegendEntry*>(entries->At(0));
  entries->Remove(entry);
  legend->Draw();
  topPad->RedrawAxis();

  bottomPad->cd();
  TH1* bottomFrame;
  if (x_min > h_total->GetXaxis()->GetXmin()) x_min = h_total->GetXaxis()->GetXmin();
  bottomFrame = bottomPad->DrawFrame(x_min, -0.1, x_max, 1.05);
  bottomFrame->GetXaxis()->CenterTitle();                  bottomFrame->GetYaxis()->CenterTitle();
  bottomFrame->GetXaxis()->SetTitle(title_x);              bottomFrame->GetYaxis()->SetTitle(eff_title_y);
  bottomFrame->GetXaxis()->SetTitleFont(font);             bottomFrame->GetYaxis()->SetTitleFont(font);
  bottomFrame->GetXaxis()->SetTitleSize(title_font_size);  bottomFrame->GetYaxis()->SetTitleSize(title_font_size);
  bottomFrame->GetXaxis()->SetTitleOffset(title_offset_x); bottomFrame->GetYaxis()->SetTitleOffset(title_offset_y);
  bottomFrame->GetXaxis()->SetLabelFont(font);             bottomFrame->GetYaxis()->SetLabelFont(font);
  bottomFrame->GetXaxis()->SetLabelSize(label_font_size);  bottomFrame->GetYaxis()->SetLabelSize(label_font_size);
  bottomFrame->GetXaxis()->SetLabelOffset(label_offset_x); bottomFrame->GetYaxis()->SetLabelOffset(label_offset_y);
  bottomFrame->GetXaxis()->SetTickLength(0.02);            bottomFrame->GetYaxis()->SetTickLength(0.02);
  bottomPad->SetLogy(log_y); bottomPad->SetLogx(log_x);
  bottomPad->SetGrid(hgrid_v, hgrid_h);
  bottomFrame->SetNdivisions(505, "y");
  teff->Draw("same");

  // Save the canvas as pdf
  TString output_pdf = canvas_nameh + ".pdf";
  gc->SaveAs(output_pdf);

  return;
}
