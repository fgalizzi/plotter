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
  TH2D* h2_distr = nullptr;
  root_file->GetObject(histo2D_name, h2_distr);
  if (!h2_distr){
    std::cout << "Check name or try to change TH2D->TH2F..." <<  std::endl;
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
  CenterTitles(h2_distr);
  
  if(rebin_x>1) h2_distr->RebinX(rebin_x);
  if(rebin_y>1) h2_distr->RebinY(rebin_y);
  
  if(x_axis_low!=0. || x_axis_up!=0.)
    h2_distr->GetXaxis()->SetRangeUser(x_axis_low, x_axis_up);
  if(y_axis_low!=0. || y_axis_up!=0.)
    h2_distr->GetYaxis()->SetRangeUser(y_axis_low, y_axis_up);
  if(z_axis_low!=0. || z_axis_up!=0.)
    h2_distr->GetZaxis()->SetRangeUser(z_axis_low, z_axis_up);
  
  std::vector<int> h_lines_colors, v_lines_colors;
  std::vector<TLine*> lines;
  
  if(x_axis_low!=0. || x_axis_up!=0.){
    std::cout << "Setting x-axis range: " << x_axis_low << " - " << x_axis_up << std::endl;
    for (size_t i=0; i<h_lines_y.size(); i++) {
      h_lines_colors.push_back(kGray+2);
      if (h_lines_x1.size() < h_lines_y.size() && h_lines_x2.size() < h_lines_y.size()) {
        h_lines_x1.push_back(h2_distr->GetXaxis()->GetXmin());
        h_lines_x2.push_back(h2_distr->GetXaxis()->GetXmax());
      }
    }
  }
  
  if(y_axis_low!=0. || y_axis_up!=0.){
    std::cout << "Setting y-axis range: " << y_axis_low << " - " << y_axis_up << std::endl;
    for (size_t i=0; i<v_lines_x.size(); i++) {
      if (v_lines_y1.size() < v_lines_x.size() && v_lines_y2.size() < v_lines_x.size()) {
        v_lines_y1.push_back(y_axis_low);
        v_lines_y2.push_back(y_axis_up);
      }
    }
  }
 
  std::cout << "dfvfg" << std::endl;
  for (size_t i=0; i<h_lines_y.size(); i++) {
    if (h_lines_x1.size() == h_lines_x2.size() && h_lines_x1.size() == h_lines_y.size()) {
      lines.push_back(make_horizontal_line(h_lines_y[i], nullptr, h_lines_colors[i], 2, 7,
                                           h_lines_x1[i], h_lines_x2[i], 0.5));
    }
    else {
      printf("Warning: Inconsistent number of horizontal line coordinates. Skipping line %zu\n", i);
      continue;
    }
  }
  
  for (size_t i=0; i<v_lines_x.size(); i++) {
    
    if (v_lines_y1.size() == v_lines_y2.size() && v_lines_y1.size() == v_lines_x.size()){
      lines.push_back(make_vertical_line(v_lines_x[i], nullptr, kGray+2, 2, 7,
                      v_lines_y1[i], v_lines_y2[i], 0.5));
    }
    else {
      std::cout << "Warning: Inconsistent number of vertical line coordinates. Skipping line " << i << std::endl;
      continue;
    }
  }

  // Gradient: Sky Blue → White → Orange
  const Int_t NColors = 999; // Number of colors in the palette
  Int_t palette[NColors];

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

  TCanvas* gc = new TCanvas(canvas_name, canvas_name, 0, 0, canvas_width, canvas_height);
  gc->SetTopMargin(canvas_top_margin);   gc->SetBottomMargin(canvas_bottom_margin);
  gc->SetLeftMargin(canvas_left_margin); gc->SetRightMargin(canvas_right_margin);
  gc->cd();
  // gc->SetRealAspectRatio();
  gc->SetLogy(log_y); gc->SetLogx(log_x); gc->SetLogz(log_z);
  gc->SetGrid(grid_v, grid_h);

  // title_offset_y *= 0.90;
  h2_distr->SetTitle("");
  h2_distr->GetXaxis()->SetTitleFont(font);             h2_distr->GetYaxis()->SetTitleFont(font);             h2_distr->GetZaxis()->SetTitleFont(font);
  h2_distr->GetXaxis()->SetTitleSize(title_font_size);  h2_distr->GetYaxis()->SetTitleSize(title_font_size);  h2_distr->GetZaxis()->SetTitleSize(title_font_size);
  h2_distr->GetXaxis()->SetTitleOffset(title_offset_x); h2_distr->GetYaxis()->SetTitleOffset(title_offset_y); h2_distr->GetZaxis()->SetTitleOffset(title_offset_y);
  h2_distr->GetXaxis()->SetLabelFont(font);             h2_distr->GetYaxis()->SetLabelFont(font);             h2_distr->GetZaxis()->SetLabelFont(font);
  h2_distr->GetXaxis()->SetLabelSize(label_font_size);  h2_distr->GetYaxis()->SetLabelSize(label_font_size);  h2_distr->GetZaxis()->SetLabelSize(label_font_size);
  h2_distr->GetXaxis()->SetLabelOffset(label_offset_x); h2_distr->GetYaxis()->SetLabelOffset(label_offset_y); h2_distr->GetZaxis()->SetLabelOffset(label_offset_y);
  h2_distr->GetXaxis()->SetNdivisions(406);             h2_distr->GetYaxis()->SetNdivisions(406);             h2_distr->GetZaxis()->SetNdivisions(406);       

  if (use_personal_palette) TColor::CreateGradientColorTable(nStops, stops, red, green, blue, NColors);
  h2_distr->SetContour(NColors);
  h2_distr->Draw("COLZ");
  if (draw_profile) h2_profile->Draw("same E1");
  for (auto& line : lines) line->Draw("same");
  gc->Modified(); gc->Update();
}
