#include "RtypesCore.h"
#include "PlotterUtils.hpp"
#include <vector>
  
// The macro plots either TGraphs with the same name but contained
// in different files, or TGraphs with different name, but in the
// same root file.
// You can easily modify the macro to plot TGraph / TGraphErrors

// ******************************************************************
// *** Files, TGraphs and settings **********************************
std::vector<TString> root_files   =  {
};

// If any subfolder, name can be "subfolder1/trgraph_name;1"
std::vector<TString> tgraph_names =  {
};

// Very comfy to quickly save the canvas from the GUI
TString canvas_name = "";

// Leave it empty if the tgraph_names are already descriptive
std::vector<TString> tgraph_titles = {
};

// ******************************************************************
// ******************************************************************

// --- Canvas -------------------------------------------------------
TString canvas_title = "";
bool horizontal_canvas = 0; // True 16:9, False 4:3
int canvas_fill_style = 0;  // 0 = transparent, 1 = solid
// --- Palette ------------------------------------------------------
// Choose among: Baseline, ColdToWarm, WarmToCold, DuneWhite
// If unknown, it will use the Baseline palette
std::string palette = "";
// --- Axis title ---------------------------------------------------
TString title_x = "";
TString title_y = "";
// --- Log scale and grid -------------------------------------------
bool log_x  = 0;
bool log_y  = 0;
bool grid_h = 0;
bool grid_v = 0;
// --- Axis range ---------------------------------------------------
// If (low==0 and up==0) it will set it automatically
double x_axis_low = 0.;
double x_axis_up  = 0.;
double y_axis_low = 0.;
double y_axis_up  = 0.;
// --- Manipulation -------------------------------------------------
bool normalize = 1; // Normalize the TGraph(s) amplitude
bool norma = 0;
double scale = 16;
bool allign = 0;    // Allign the TGraph(s) to their maximum
double max_position_percentage = 0.15;
double x_rescale = 1.; // Rescale the x-axis of the TGraph(s) by this factor
double x_shift   = 0.; // Apply offset to x-axis of the TGraph(s)
std::vector<double> x_shifts = {}; // Apply x-shift to i-th graph
bool subtract_first_point_yvalue = 0; // Subtract the y-value of the first point to all the points of the TGraph(s)
std::vector<int> points_to_remove = {}; // Indices of the points to remove from the TGraph(s) (0-based index)
// --- Graph settings -----------------------------------------------
// Draw Option Ref: https://root.cern.ch/doc/master/classTGraphPainter.html
const char* draw_option = "pe"; // Generally, lp for TGraphs and pe for TGraphErrors
int g_line_width = 2; // Line width of the TGraph(s)
int line_style = 1; // Line style of the TGraph(s)
float line_opacity = 0.25; // Opacity of the lines in the TGraph(s)
float end_error_size = 5.2;
float marker_size = 0.9; // Size of the markers in the TGraph(s)
int marker_style = 20; // Style of the markers in the TGraph(s)
bool disentangle_point_and_line = 1; // If true, the line and the points will be drawn separately, with different styles
std::vector<int> color_indices = {0, 1, 2, -1}; // Indices of the colors to use from the palette
std::vector<int> marker_styles = {}; // see: https://root.cern.ch/doc/master/classTAttMarker.html
std::vector<float> marker_sizes  = {}; // If empty, it will use the default marker size
std::vector<int> line_widths = {1, 1, 1, 2};
std::vector<int> line_styles = {};
std::vector<float> line_opacities = {0.45, 0.45, 0.45, 0.55};
// --- Legend settings ----------------------------------------------
const char* header = "";
bool show_legend = 1;
int legend_ncolumns = 1;
float legend_fill_alpha = 0.; // Fill alpha of the legend
float margin = 0.2;
const char* entry_opt = "p"; // Options for the legend entries
float legend_marker_size = 1.7;
// Legend position: "auto" puts it in the frame corner covering the fewest
// data points and prints the coordinates to pin it; "tr", "tl", "tc", "br",
// "bl", "bc" force a corner; "manual" uses legend_x1..legend_y2 below.
// The box size follows the entries; the text size is never changed.
std::string legend_pos = "auto";
double legend_x1 = 0.74;
double legend_x2 = legend_x1+0.15;
double legend_y1 = 0.69;
double legend_y2 = legend_y1+0.24;
std::vector<int> legend_entries_to_remove = {}; // Indices of the legend entries to remove (0-based index)
// --- OptStat ------------------------------------------------------
bool  show_stat_box = 1;
float stat_box_alpha = 1.0; // Opacity of the stat box
// --- Dune Marker --------------------------------------------------
std::string dune_marker = ""; // "preliminary", "simulation", "mytag",
                              // or any other text for a custom tag
// --- Horizontal lines ---------------------------------------------
std::vector<double> h_lines_y = {};
std::vector<double> h_lines_x1 = {};
std::vector<double> h_lines_x2 = {};
std::vector<int> h_lines_color_indices = {};
std::vector<double> h_lines_opacities = {};
std::vector<double> h_bands_hw = {};
// --- Vertical lines -----------------------------------------------
std::vector<double> v_lines_x = {};
std::vector<double> v_lines_y1 = {};
std::vector<double> v_lines_y2 = {};
std::vector<int> v_lines_color_indices = {};
std::vector<double> v_lines_opacities = {};
std::vector<double> v_bands_hw = {};

// ***************************************************************
// ***************************************************************

void TMultiGraph_line(){
  SetMyStyle();
  gStyle->SetEndErrorSize(end_error_size);
  gStyle->SetOptStat(0);
  if (show_stat_box){
    gStyle->SetOptFit(11);
    gStyle->SetFitFormat("5.3f"); // f=fixed; g=meaningful digit
  }

  auto inputs = pair_inputs(root_files, tgraph_names);
  TMultiGraph* mg = new TMultiGraph();
  std::vector<Int_t> color_list = set_palette(palette, inputs.size());
  std::vector<TGraph*> g_lines; // line-only clones, when disentangle_point_and_line

  for (size_t i=0; i<inputs.size(); i++){
    const TString& file_name = inputs[i].first;
    const TString& tg_name   = inputs[i].second;

    // TGraph* also holds TGraphErrors / TGraphAsymmErrors
    TGraph* g = nullptr;
    TFile input_file(file_name, "READ");
    input_file.GetObject(tg_name, g);
    input_file.Close();
    if (!g) {
      std::cout << "TGraph " << tg_name << " not found in file " << file_name << std::endl;
      continue;
    }

    // Manipulation
    if (subtract_first_point_yvalue) g_subract_first_point_yvalue(g);
    if (allign)         g = g_allign_maximum(g, max_position_percentage);
    if (normalize)      g_normalize(g, scale, norma);
    if (x_rescale!=1.)  g_xrescale(g, x_rescale);
    if (x_shift!=0.)    g_xshift(g, x_shift);
    if (i < x_shifts.size()) g_xshift(g, x_shifts[i]);
    if (points_to_remove.size()>0) g_remove_points(g, points_to_remove);

    // Style
    const int    color   = palette_color(color_list, pick(color_indices, i, int(i)));
    const int    l_style = pick(line_styles, i, line_style);
    const int    l_width = pick(line_widths, i, g_line_width);

    g->SetFillStyle(0);
    g->SetLineStyle(disentangle_point_and_line ? 0 : l_style);
    g->SetLineWidth(l_width);
    g->SetLineColor(color);
    g->SetMarkerColor(color);
    g->SetMarkerStyle(pick(marker_styles, i, marker_style));
    g->SetMarkerSize(pick(marker_sizes, i, marker_size));
    if (i < tgraph_titles.size()) g->SetTitle(tgraph_titles[i]);

    CenterTitles(g);
    mg->Add(g, draw_option);

    if (disentangle_point_and_line){
      TGraph* g_line = static_cast<TGraph*>(g->Clone());
      g_line->SetLineStyle(l_style);
      g_line->SetLineWidth(l_width);
      g_line->SetLineColorAlpha(color, pick(line_opacities, i, line_opacity));
      g_line->SetMarkerStyle(0);
      g_lines.push_back(g_line);
    }
  }

  if (horizontal_canvas) use_horizontal_canvas();
  TCanvas* gc = make_canvas(canvas_name);
  gc->SetLogy(log_y); gc->SetLogx(log_x);
  gc->SetGrid(grid_v, grid_h);
  gc->SetFillStyle(canvas_fill_style);
  if (!grid_v) gc->SetTickx(0);
  if (!grid_h) gc->SetTicky(0);

  mg->SetTitle(canvas_title);
  style_xy_axes(mg->GetXaxis(), mg->GetYaxis(), title_x, title_y);
  mg->Draw("ape");

  // --- Axis ranges ----------------------------------------------------------
  if (x_axis_low!=0. || x_axis_up!=0.) mg->GetXaxis()->SetRangeUser(x_axis_low, x_axis_up);
  else {
    x_axis_low = mg->GetXaxis()->GetXmin();
    x_axis_up  = mg->GetXaxis()->GetXmax();
  }
  if (y_axis_low!=0. || y_axis_up!=0.) mg->GetYaxis()->SetRangeUser(y_axis_low, y_axis_up);
  else {
    y_axis_low = mg->GetYaxis()->GetXmin();
    y_axis_up  = mg->GetYaxis()->GetXmax();
  }
  gc->Modified(); gc->Update();

  // --- Lines ----------------------------------------------------------------
  // Missing or negative colour indices give grey lines
  auto line_colors = [&](const std::vector<double>& pos, const std::vector<int>& idxs){
    std::vector<int> colors;
    for (size_t i=0; i<pos.size(); i++)
      colors.push_back(palette_color(color_list, pick(idxs, i, -1), kGray+2));
    return colors;
  };
  RefLines ref_lines;
  add_ref_lines(ref_lines, true,  h_lines_y, h_lines_x1, h_lines_x2, x_axis_low, x_axis_up,
                line_colors(h_lines_y, h_lines_color_indices), h_lines_opacities, 0.3, h_bands_hw);
  add_ref_lines(ref_lines, false, v_lines_x, v_lines_y1, v_lines_y2, y_axis_low, y_axis_up,
                line_colors(v_lines_x, v_lines_color_indices), v_lines_opacities, 0.3, v_bands_hw);

  ref_lines.Draw();
  for (auto* g_line : g_lines) g_line->Draw("L");

  draw_tag(dune_marker);
  if (show_stat_box) style_stat_box(stat_box_alpha);

  // --- Legend (last, so it can avoid data, stat box and tag) -----------------
  if (show_legend){
    auto legend = build_legend(gc, entry_opt,
                               legend_x1, legend_y1, legend_x2, legend_y2,
                               legend_ncolumns, margin, legend_fill_alpha, legend_marker_size, mg);
    if (header[0] != '\0') legend->SetHeader(header);
    RemoveLegendEntries(legend, legend_entries_to_remove);
    place_legend(legend, gc, legend_pos);
    legend->Draw();
  }
  gc->Modified(); gc->Update();
}
