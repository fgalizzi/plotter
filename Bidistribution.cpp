#include "TH2.h"
#include "TStyle.h"
#include "PlotterUtils.hpp"
#include "TProfile.h"

// The macro plots either TGraphs with the same name but contained
// in different files, or TGraphs with different name, but in the
// same root file.
// You can easily modify the macro to plot TGraph / TGraphErrors

// ***************************************************************
// *** Files, TGraphs and settings *******************************
TString root_file_name   =  "";

// If any subfolder, name can be "subfolder1/trgraph_name;1"
TString histo2D_name =  "";

TString canvas_name = "";
// ***************************************************************
// ***************************************************************

// Settings
bool display_opstat = 1;
int  OptStat = 1110;

TString title   = "";
TString title_x = "";
TString title_y = "";

bool square_canvas = 1;
bool use_personal_palette = 0;

bool log_x  = 0;
bool log_y  = 0;
bool log_z  = 1;
bool grid_h = 0;
bool grid_v = 0;

double white_position = 0.5; // Position of the white color in the gradient (0.0 - 1.0)

int rebin_x = 1; // Rebinning in x (no-rebin if 1)
int rebin_y = 1; // Rebinning in y

double x_axis_low = 0.; // Use default if both are 0.
double x_axis_up  = 0.;
double y_axis_low = 0.;
double y_axis_up  = 0.;
double z_axis_low = 0.;
double z_axis_up  = 0.;

// --- Profile ------------------------------------------------------
bool draw_profile = 0;
const char* profile_option = ""; // "" error of the mean, "s" std

// --- Horizontal lines ---------------------------------------------
std::vector<double> h_lines_y = {};
std::vector<double> h_lines_x1 = {};
std::vector<double> h_lines_x2 = {};
// --- Vertical lines -----------------------------------------------
std::vector<double> v_lines_x = {};
std::vector<double> v_lines_y1 = {};
std::vector<double> v_lines_y2 = {};

void Bidistribution(){
  SetMyStyle();

  if (display_opstat){
    gStyle->SetOptFit(1111); gStyle->SetOptTitle(0);
    gStyle->SetStatX(0.88); gStyle->SetStatY(0.89);
    gStyle->SetOptStat(OptStat);
    gStyle->SetStatFontSize(0.035);
    gStyle->SetStatBorderSize(0);
  }
  else {
    gStyle->SetOptStat(0000);
  }
  
  TFile* root_file = TFile::Open(root_file_name, "READ");
  if (!root_file || root_file->IsZombie()) {
    std::cout << "Cannot open " << root_file_name << std::endl;
    return;
  }
  TH2* h2_distr = nullptr; // TH2D, TH2F, TH2I...
  root_file->GetObject(histo2D_name, h2_distr);
  if (!h2_distr){
    std::cout << "TH2 " << histo2D_name << " not found in " << root_file_name << std::endl;
    return;
  }

  TProfile* h2_profile = nullptr;
  if (draw_profile) {
    h2_profile = h2_distr->ProfileX(profile_option);
    h2_profile->SetLineColor(kBlack);
    h2_profile->SetMarkerColor(kBlack);
    h2_profile->SetMarkerStyle(21);
  }


  if (h2_distr->GetXaxis()->GetTitle() != title_x && title_x != "") {
    h2_distr->GetXaxis()->SetTitle(title_x);
  }
  if (h2_distr->GetYaxis()->GetTitle() != title_y && title_y != "") {
    h2_distr->GetYaxis()->SetTitle(title_y);
  }
  if (h2_distr->GetTitle() != title && title != "") {
    h2_distr->SetTitle(title);
  }
  
  if(rebin_x>1) h2_distr->RebinX(rebin_x);
  if(rebin_y>1) h2_distr->RebinY(rebin_y);
  
  if(x_axis_low!=0. || x_axis_up!=0.)
    h2_distr->GetXaxis()->SetRangeUser(x_axis_low, x_axis_up);
  if(y_axis_low!=0. || y_axis_up!=0.)
    h2_distr->GetYaxis()->SetRangeUser(y_axis_low, y_axis_up);
  if(z_axis_low!=0. || z_axis_up!=0.)
    h2_distr->GetZaxis()->SetRangeUser(z_axis_low, z_axis_up);
  
  // Lines default to the visible axis range
  TAxis* ax_x = h2_distr->GetXaxis();
  TAxis* ax_y = h2_distr->GetYaxis();
  const double vis_x_low = ax_x->GetBinLowEdge(ax_x->GetFirst());
  const double vis_x_up  = ax_x->GetBinUpEdge(ax_x->GetLast());
  const double vis_y_low = ax_y->GetBinLowEdge(ax_y->GetFirst());
  const double vis_y_up  = ax_y->GetBinUpEdge(ax_y->GetLast());

  RefLines ref_lines;
  add_ref_lines(ref_lines, true,  h_lines_y, h_lines_x1, h_lines_x2, vis_x_low, vis_x_up, {}, {}, 0.5);
  add_ref_lines(ref_lines, false, v_lines_x, v_lines_y1, v_lines_y2, vis_y_low, vis_y_up, {}, {}, 0.5);

  // Gradient: Sky Blue → White → Orange
  const Int_t NColors = 999; // Number of colors in the palette

  const Int_t nStops = 3;
  Double_t stops[nStops] = {0.0, white_position, 1.0};

  Double_t red[nStops]   = {0.35, 1.0, 0.90};
  Double_t green[nStops] = {0.70, 1.0, 0.60};
  Double_t blue[nStops]  = {0.90, 1.0, 0.00};

  if (square_canvas) {
    canvas_height = canvas_width;
    canvas_width *= 1.2;
    canvas_left_margin  *= 1.15;
    canvas_right_margin *= 6.85;
  }

  TCanvas* gc = make_canvas(canvas_name);
  // gc->SetRealAspectRatio();
  gc->SetLogy(log_y); gc->SetLogx(log_x); gc->SetLogz(log_z);
  gc->SetGrid(grid_v, grid_h);

  // title_offset_y *= 0.90;
  h2_distr->SetTitle("");
  style_axis(h2_distr->GetXaxis(), title_offset_x, label_offset_x);
  style_axis(h2_distr->GetYaxis(), title_offset_y, label_offset_y);
  style_axis(h2_distr->GetZaxis(), title_offset_y, label_offset_y);
  for (TAxis* axis : {h2_distr->GetXaxis(), h2_distr->GetYaxis(), h2_distr->GetZaxis()})
    axis->SetNdivisions(406);

  if (use_personal_palette) TColor::CreateGradientColorTable(nStops, stops, red, green, blue, NColors);
  h2_distr->SetContour(NColors);
  h2_distr->Draw("COLZ");
  if (draw_profile) h2_profile->Draw("same E1");
  ref_lines.Draw();
  gc->Modified(); gc->Update();
}
