// ROOT
#include "RtypesCore.h"
#include "TGraph.h"
#include "TString.h"
#include "TMultiGraph.h"
#include "TH1.h"
#include "TH2.h"
#include "TColor.h"
#include "TStyle.h"
#include "TLine.h"
#include "TCanvas.h"
#include <TBox.h>
#include <TFile.h>
#include <TLegend.h>
#include <TLegendEntry.h>
#include <TF1.h>
#include <TMath.h>
#include <TEfficiency.h>
#include <TGaxis.h>
#include "TLatex.h"
#include "TPaveStats.h"
#include "TPave.h"
#include <map>
#include "TGraphErrors.h"
#include "TGraphAsymmErrors.h"
#include "Rtypes.h"
// GENERAL
#include <algorithm>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>
#include <iostream>
#include <cmath>
#include <cstdio>


// --- STYLE --------------------------------------------------------
int line_width = 6;

int canvas_width  = 1200;
int canvas_height = 900;
float canvas_top_margin    = 0.05;
float canvas_bottom_margin = 0.13;
float canvas_left_margin   = 0.12;
float canvas_right_margin  = 0.02;

int   font = 132;
float title_font_size = 0.056;
float label_font_size = 0.052;
float title_offset_x = 1.1;
float label_offset_x = 0.007;
float label_offset_y = 0.01;
float title_offset_y = 1.12;


// --- COLORS -------------------------------------------------------
const TColor kOIBlueGreen(TColor::GetFreeColorIndex(), 0.00, 0.60, 0.50);
const TColor kOIRedPurple(TColor::GetFreeColorIndex(), 0.80, 0.60, 0.70);
const TColor kOIBlue(TColor::GetFreeColorIndex(),      0.00, 0.45, 0.70);
const TColor kOISkyBlue(TColor::GetFreeColorIndex(),   0.35, 0.70, 0.90);
const TColor kOIYellow(TColor::GetFreeColorIndex(),    0.95, 0.90, 0.25);
const TColor kOIOrange(TColor::GetFreeColorIndex(),    0.90, 0.60, 0.00);
const TColor kOIVermilion(TColor::GetFreeColorIndex(), 0.80, 0.40, 0.00);
const TColor kBlack_(TColor::GetFreeColorIndex(), 0., 0., 0.);
const TColor kWhite_(TColor::GetFreeColorIndex(), 1., 1., 1.);

// DUNE
std::vector<TColor> TColor_list  = {kOIVermilion, kOISkyBlue, kOIOrange,
                                    kOIBlueGreen, kOIRedPurple, kOIBlue, kOIYellow, kBlack_};  
std::vector<TColor> TColor_listw = {kOIVermilion, kOISkyBlue, kOIOrange,
                                    kOIBlueGreen, kOIRedPurple, kOIBlue, kOIYellow, kBlack_, kWhite_};  

// Indices of nSteps colours interpolated through the given stops
inline std::vector<Int_t> gradient_palette(Int_t nSteps, std::vector<Double_t> stops,
                                           std::vector<Double_t> red,
                                           std::vector<Double_t> green,
                                           std::vector<Double_t> blue) {
  Int_t firstIndex = TColor::CreateGradientColorTable(stops.size(), stops.data(),
                                                      red.data(), green.data(), blue.data(), nSteps);
  std::vector<Int_t> colors;
  for (int i = 0; i < nSteps; ++i) colors.push_back(firstIndex + i);
  return colors;
}

// Cold<->warm palettes built from DUNE's kOIBlue ... kOIVermilion
inline std::vector<Int_t> createColdToWarmPalette(Int_t nSteps) {
  return gradient_palette(nSteps, {0.0, 0.25, 0.5, 0.75, 1.0},
                          {0.00, 0.35, 0.95, 0.90, 0.80},
                          {0.45, 0.70, 0.90, 0.60, 0.40},
                          {0.70, 0.90, 0.25, 0.00, 0.00});
}

inline std::vector<Int_t> createWarmToColdPalette(Int_t nSteps){
  return gradient_palette(nSteps, {0.0, 0.20, 0.45, 0.75, 1.0},
                          {0.80, 0.90, 0.95, 0.35, 0.00},
                          {0.40, 0.60, 0.90, 0.70, 0.45},
                          {0.00, 0.00, 0.25, 0.90, 0.70});
}

inline std::vector<Int_t> color_numbers(const std::vector<TColor>& colors) {
  std::vector<Int_t> numbers;
  for (const auto& color : colors) numbers.push_back(color.GetNumber());
  return numbers;
}

// Choose among: Default, ColdToWarm, WarmToCold, DuneWhite, fit
inline std::vector<Int_t> set_palette(std::string palette = "Default", int n_colors = 0) {
  if (palette == "ColdToWarm") return createColdToWarmPalette(n_colors);
  if (palette == "WarmToCold") return createWarmToColdPalette(n_colors);
  if (palette == "DuneWhite")  return color_numbers(TColor_listw);
  if (palette == "fit")        return {kBlack, kRed};
  return color_numbers(TColor_list);
}

// Colour number for a palette index; a negative index gives the fallback
inline int palette_color(const std::vector<Int_t>& colors, int idx, int fallback = kBlack) {
  if (idx < 0 || colors.empty()) return fallback;
  return colors[idx % colors.size()];
}

// v[i] if the vector is long enough, otherwise the fallback
template<typename T>
inline T pick(const std::vector<T>& v, size_t i, T fallback) {
  return i < v.size() ? v[i] : fallback;
}

// --- WATERMARKS AND LABELS ----------------------------------------
inline TLatex * TextLabel(const std::string & text, double xLoc, double yLoc, short color=kBlue,
    ETextAlign hAlign=kHAlignLeft, ETextAlign vAlign=kVAlignTop)
{
  auto txtObj = new TLatex(xLoc, yLoc, text.c_str());
  txtObj->SetTextColor(color);
  txtObj->SetNDC();
  txtObj->SetTextSize(2 / 30.);
  txtObj->SetTextAlign(hAlign + vAlign);
  txtObj->Draw();

  return txtObj;
}
inline TLatex * TextLabel(const std::string & text, ETextAlign align, bool inFrame=true, short color=kBlue)
{
  auto hAlign = static_cast<ETextAlign>(align - (align % 10));
  auto vAlign = static_cast<ETextAlign>(align % 10);
  float xloc = (hAlign == kHAlignRight) ? 0.85 : ((hAlign == kHAlignLeft) ? 0.18 : 0.525);
  float yloc = (vAlign == kVAlignTop) ? (inFrame ? 0.87 : 0.96) : ((vAlign == kVAlignBottom) ? 0.13 : 0.5);
  return TextLabel(text, xloc, yloc, color, hAlign, vAlign);
}
/// Return the "DUNE" part of the watermark string, which may have its own styling
inline std::string DUNEWatermarkString()
{
  return "#font[62]{DUNE}";
}

/// Write a "DUNE Preliminary" tag
inline TLatex* Preliminary(ETextAlign loc=static_cast<ETextAlign>(kHAlignLeft + kVAlignTop), bool inFrame=true)
{
  return TextLabel(DUNEWatermarkString() + " Preliminary", loc, inFrame, kBlack);
}

/// My tag
inline TLatex* MyTag(ETextAlign loc=static_cast<ETextAlign>(kHAlignRight + kVAlignCenter), bool inFrame=true)
{
  auto my_tag = TextLabel("#font[62]{@Federico Galizzi}", loc, inFrame, kBlack);
  my_tag->SetTextSize(0.035);
  my_tag->SetTextAngle(270);
  return my_tag;
}


/// My tag
inline TLatex* CustomTag(std::string custom_tag, ETextAlign loc=static_cast<ETextAlign>(kHAlignRight + kVAlignCenter), bool inFrame=true)
{
  std::string label = "#font[62]{" + custom_tag + "}";
  auto my_tag = TextLabel(label, loc, inFrame, kBlack);
  my_tag->SetTextSize(0.035);
  return my_tag;
}
// CustomTag with tunable TextSize
inline TLatex* CustomTag(std::string custom_tag, float text_size){
  std::string label = "#font[62]{" + custom_tag + "}";
  auto my_tag = TextLabel(label, static_cast<ETextAlign>(kHAlignRight + kVAlignCenter), true, kBlack);
  my_tag->SetTextSize(text_size);
  return my_tag;
}



/// "DUNE Simulation" tag
inline TLatex* Simulation(ETextAlign loc=static_cast<ETextAlign>(kHAlignLeft + kVAlignTop), bool inFrame=true)
{
  return TextLabel(DUNEWatermarkString() + " Simulation", loc, inFrame, kBlack);
}

/// Draw the tag chosen in a macro: "preliminary", "simulation", "mytag",
/// any other non-empty text as a custom tag, nothing if empty.
inline void draw_tag(const std::string& tag) {
  if (tag.empty()) return;
  if      (tag == "preliminary") Preliminary();
  else if (tag == "simulation")  Simulation();
  else if (tag == "mytag")       MyTag();
  else                           CustomTag(tag);
}

inline void SetMyStyle(){
  // Axis titles ------------------------------------------
  gStyle->SetTitleFont(font, "xyz");
  gStyle->SetTitleFontSize(title_font_size);
  gStyle->SetTitleOffset(title_offset_x, "x");
  gStyle->SetTitleOffset(title_offset_y, "y");
  
  // Axis labels ------------------------------------------
  gStyle->SetLabelFont(font, "xyz");
  gStyle->SetLabelSize(label_font_size, "xyz");
  gStyle->SetTitleOffset(title_offset_x, "x");
  gStyle->SetLabelOffset(label_offset_y, "y");

  gStyle->SetPadTickX(1); // Ticks on the upper border
  gStyle->SetPadTickY(1);
  gStyle->SetTickLength(0.033, "xyz");
  gStyle->SetNdivisions(506, "xyz");

  // Pad --------------------------------------------------
  gStyle->SetPadLeftMargin(0.12);
  gStyle->SetPadRightMargin(0.11);
  gStyle->SetPadTopMargin(0.10);
  gStyle->SetPadBottomMargin(0.15);

  // Frame ------------------------------------------------
  gStyle->SetFrameLineWidth(1);

  // Palette ----------------------------------------------
  gStyle->SetPalette(kSunset); 
  gStyle->SetNumberContours(255);

  // Grid -------------------------------------------------
  gStyle->SetGridStyle(1);
  gStyle->SetGridColor(TColor::GetColorTransparent(kGray+1, 0.20));
}

inline void CenterTitles(TH1 *histo)
  {
    histo->GetXaxis()->CenterTitle();
    histo->GetYaxis()->CenterTitle();
    histo->GetZaxis()->CenterTitle();
  }

inline void CenterTitles(TGraph *histo)
  {
    histo->GetXaxis()->CenterTitle();
    histo->GetYaxis()->CenterTitle();
  }



// --- CANVAS AND AXES ----------------------------------------------
/// Switch the style globals to a 16:9 canvas
inline void use_horizontal_canvas() {
  canvas_width = 1600;
  title_offset_y *= 0.8;
  title_offset_x *= 0.9;
  canvas_left_margin /= 1.2;
}

/// Canvas with the margins from the style globals (or the ones given)
inline TCanvas* make_canvas(const TString& name,
                            double top    = canvas_top_margin,
                            double bottom = canvas_bottom_margin,
                            double left   = canvas_left_margin,
                            double right  = canvas_right_margin) {
  TCanvas* c = new TCanvas(name, name, 0, 0, canvas_width, canvas_height);
  c->SetTopMargin(top);   c->SetBottomMargin(bottom);
  c->SetLeftMargin(left); c->SetRightMargin(right);
  c->cd();
  return c;
}

/// Font, size and offsets from the style globals. A null title keeps the
/// current one; a negative tick length keeps the current one.
inline void style_axis(TAxis* axis, double title_offset, double label_offset,
                       double tick_length = -1., const char* title = nullptr) {
  axis->CenterTitle();
  if (title) axis->SetTitle(title);
  axis->SetTitleFont(font);   axis->SetTitleSize(title_font_size);
  axis->SetTitleOffset(title_offset);
  axis->SetLabelFont(font);   axis->SetLabelSize(label_font_size);
  axis->SetLabelOffset(label_offset);
  if (tick_length >= 0.) axis->SetTickLength(tick_length);
}

/// Style the x and y axes of a frame / histo / multigraph
inline void style_xy_axes(TAxis* x, TAxis* y, const char* title_x, const char* title_y,
                          double tick_length = 0.02) {
  style_axis(x, title_offset_x, label_offset_x, tick_length, title_x);
  style_axis(y, title_offset_y, label_offset_y, tick_length, title_y);
}

/// Borderless stat box in the macro font. Call after the pad is drawn.
inline void style_stat_box(float alpha) {
  gPad->Update();
  TPaveStats* stat_box = static_cast<TPaveStats*>(gPad->GetPrimitive("stats"));
  if (!stat_box) return;
  stat_box->SetBorderSize(0);
  stat_box->SetTextFont(font);
  stat_box->SetTextSize(title_font_size);
  stat_box->SetFillColorAlpha(kWhite, alpha);
}

// --- INPUTS -------------------------------------------------------
/// Pair ROOT files with object names: one file and many names, many files
/// and one name, or the i-th file with the i-th name.
inline std::vector<std::pair<TString, TString>>
pair_inputs(const std::vector<TString>& files, const std::vector<TString>& names) {
  std::vector<std::pair<TString, TString>> inputs;
  if (files.empty() || names.empty()) return inputs;
  const size_t n = std::max(files.size(), names.size());
  for (size_t i = 0; i < n; i++)
    inputs.emplace_back(files.size() == n ? files[i] : files[0],
                        names.size() == n ? names[i] : names[0]);
  return inputs;
}

template<typename T>
inline void vector_roll(std::vector<T>& vec, int roll){
  if (roll > 0) std::rotate(vec.begin(), vec.begin()+vec.size()-roll, vec.end());
  if (roll < 0) std::rotate(vec.begin(), vec.begin()-roll, vec.end());
  return;
}

// --- HISTOS -------------------------------------------------------
template<typename T>
inline void make_histo_cute(T h, int line_width = 6,
                     int idx_color = 1,
                     double fill_alpha = 0.,
                     bool show_marker = false,
                     double marker_size = 1.,
                     double marker_alpha = 0.5){
  int ncolor;
  if (idx_color==-1) ncolor = 1;
  else               ncolor = idx_color;
  // else               ncolor = TColor_list[idx_color % TColor_list.size()].GetNumber();

  h->SetLineWidth(line_width);
  h->SetLineColor(ncolor);
  h->SetMarkerColor(ncolor);
  h->SetFillColorAlpha(ncolor, fill_alpha);
 
  if (show_marker){
    h->SetMarkerStyle(21);
    h->SetMarkerSize(marker_size);
    h->SetLineColorAlpha(ncolor, marker_alpha);
  }

}

inline TH1* get_histo_from_eff(TEfficiency* eff){
  const TH1* h_total = eff->GetTotalHistogram();
  const TAxis* ax = h_total->GetXaxis();

  TH1D* h_eff = nullptr;

  // Variable binning
  if (ax->GetXbins()->GetSize() > 0) {

    h_eff = new TH1D(
      "h_eff",
      eff->GetTitle(),
      ax->GetNbins(),
      ax->GetXbins()->GetArray()
    );

  }
  // Fixed-width binning
  else {

    h_eff = new TH1D(
      "h_eff",
      eff->GetTitle(),
      ax->GetNbins(),
      ax->GetXmin(),
      ax->GetXmax()
    );
  }

  for (int i = 1; i <= h_eff->GetNbinsX(); ++i) {
    h_eff->SetBinContent(i, eff->GetEfficiency(i));
    h_eff->SetBinError(i, eff->GetEfficiencyErrorUp(i));
  }

  return h_eff;
}

// --- GRAPHS -------------------------------------------------------
template<typename T>
T* g_allign_maximum(T* g, double max_position_percentage){
  std::vector<double> y, x;

  int n = g->GetN();

  for (int i = 0; i < n; ++i) {
    x.push_back(g->GetX()[i]);
    y.push_back(g->GetY()[i]);
  }

  int max_index = std::distance(y.begin(), std::max_element(y.begin(), y.end())); 
  vector_roll(y, -max_index+int(max_position_percentage*double(n)));

  T* g2 = new T(n, &x[0], &y[0]);

  return g2;
}

// Scale the y values (and y errors, if any) by scale/max(y), or by scale if !norm.
inline void g_normalize(TGraph* g, double scale, bool norm=1){
  const int n = g->GetN();
  if (n == 0) return;
  const double max = norm ? TMath::MaxElement(n, g->GetY()) : 1.;
  const double factor = scale/max;

  auto scale_array = [&](double* a){
    if (!a) return;
    for (int i = 0; i < n; i++) a[i] *= factor;
  };
  scale_array(g->GetY());
  scale_array(g->GetEY());
  scale_array(g->GetEYlow());
  scale_array(g->GetEYhigh());
}

inline void g_xshift(TGraph* graph, double shift) {
  int n = graph->GetN();
  double* x = graph->GetX();

  for (int i = 0; i < n; ++i) x[i] += shift;
}

inline void g_xrescale(TGraph* graph, double scale) {
  int n = graph->GetN();
  double* x = graph->GetX();

  for (int i = 0; i < n; ++i) x[i] *= scale;
}

inline void g_subract_first_point_yvalue(TGraph* graph) {
  int n = graph->GetN();
  double y0 = graph->GetY()[0];

  for (int i = 0; i < n; ++i) graph->SetPointY(i, graph->GetY()[i] - y0);
}

template<typename T>
inline void g_remove_points(T* graph, const std::vector<int>& indices_to_remove) {
  std::vector<int> sorted(indices_to_remove);
  std::sort(sorted.begin(), sorted.end(), std::greater<int>());
  sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
  for (int index : sorted) graph->RemovePoint(index);
}

// --- LINES ---------------------------------------------------------
inline TLine* make_line(double x1, double y1, double x2, double y2,
                 int color = kGray+2, int width = 2, int style = 7, double opacity = 0.) {
  TLine* line = new TLine(x1, y1, x2, y2);
  line->SetLineColorAlpha(color, opacity);
  line->SetLineWidth(width);
  line->SetLineStyle(style);
  return line;
}

inline TLine* make_horizontal_line(double y, TMultiGraph* mg = nullptr,
                            int color = kGray+2, int width = 2, int style = 7,
                            double x_min = 0., double x_max = 0., double opacity = 0.) {
  if (x_min == x_max) {
    x_min = mg->GetXaxis()->GetXmin();
    x_max = mg->GetXaxis()->GetXmax();
  }
  return make_line(x_min, y, x_max, y, color, width, style, opacity);
}

inline TLine* make_vertical_line(double x, TMultiGraph* mg,
                          int color = kGray+2, int width = 2, int style = 7,
                          double y_min = 0., double y_max = 0., double opacity = 0.) {
  if (y_min == y_max) {
    y_min = mg->GetYaxis()->GetXmin();
    y_max = mg->GetYaxis()->GetXmax();
  }
  return make_line(x, y_min, x, y_max, color, width, style, opacity);
}

// --- BANDS ---------------------------------------------------------

inline TBox* make_band(double x1, double y1, double x2, double y2,
                       int color = kGray + 2, double alpha = 0.25) {
  auto* band = new TBox(std::min(x1, x2), std::min(y1, y2),
                        std::max(x1, x2), std::max(y1, y2));

  band->SetFillStyle(1001); // Solid fill
  band->SetFillColorAlpha(color, alpha);
  band->SetLineWidth(0);   // No outline

  return band;
}

inline TBox* make_horizontal_band(double y, double half_width,
                                  TMultiGraph* mg,
                                  int color = kGray + 2,
                                  double alpha = 0.25,
                                  double x_min = 0.,
                                  double x_max = 0.) {
  if (x_min == x_max) {
    x_min = mg->GetXaxis()->GetXmin();
    x_max = mg->GetXaxis()->GetXmax();
  }

  return make_band(x_min, y-half_width, x_max, y+half_width, color, alpha);
}

inline TBox* make_vertical_band(double x_low, double x_high,
                                TMultiGraph* mg,
                                int color = kGray + 2,
                                double alpha = 0.25,
                                double y_min = 0.,
                                double y_max = 0.) {
  if (y_min == y_max) {
    y_min = mg->GetYaxis()->GetXmin();
    y_max = mg->GetYaxis()->GetXmax();
  }

  return make_band(x_low, y_min, x_high, y_max, color, alpha);
}

// --- REFERENCE LINES ---------------------------------------------
/// Lines (and optional bands) at fixed positions, drawn together
struct RefLines {
  std::vector<TLine*> lines;
  std::vector<TBox*>  bands;
  void Draw() const {
    for (auto* band : bands) band->Draw();
    for (auto* line : lines) line->Draw();
  }
};

/// Add horizontal lines at y=pos[i] (or vertical at x=pos[i]) spanning
/// [low[i], high[i]], falling back to [default_low, default_high].
/// band_half_widths[i] > 0 adds a shaded band of that half-width.
inline void add_ref_lines(RefLines& out, bool horizontal,
                          const std::vector<double>& pos,
                          const std::vector<double>& low, const std::vector<double>& high,
                          double default_low, double default_high,
                          const std::vector<int>& colors = {},
                          const std::vector<double>& opacities = {}, double default_opacity = 0.3,
                          const std::vector<double>& band_half_widths = {},
                          double band_alpha = 0.05) {
  for (size_t i = 0; i < pos.size(); i++) {
    const double p  = pos[i];
    const double lo = pick(low, i, default_low);
    const double hi = pick(high, i, default_high);
    const int color = pick(colors, i, int(kGray+2));
    const double opacity = pick(opacities, i, default_opacity);
    if (horizontal) out.lines.push_back(make_line(lo, p, hi, p, color, 2, 7, opacity));
    else            out.lines.push_back(make_line(p, lo, p, hi, color, 2, 7, opacity));

    const double hw = pick(band_half_widths, i, 0.);
    if (hw <= 0.) continue;
    if (horizontal) out.bands.push_back(make_band(lo, p-hw, hi, p+hw, color, band_alpha));
    else            out.bands.push_back(make_band(p-hw, lo, p+hw, hi, color, band_alpha));
  }
}

// --- LEGENDS -------------------------------------------------------
template<typename T>
inline TLegend* build_legendh(T* gc, const char* opt="lpe", float legend_marker_size=1,
                              double x1=0.7, double y1=0.7, double x2=0.9, double y2=0.9,
                              int n_columns=1, float margin=0.4, float fill_alpha=0.0) {

  TLegend* legend = new TLegend(x1, y1, x2, y2);

  legend->SetBorderSize(0);
  legend->SetTextSize(label_font_size);
  legend->SetTextFont(font);
  legend->SetNColumns(n_columns);
  legend->SetEntrySeparation(0.2);
  legend->SetMargin(margin);
  if (fill_alpha > 0.0) {
    legend->SetFillStyle(1001);
    legend->SetFillColorAlpha(kWhite, fill_alpha);
  }
  else {
    legend->SetFillStyle(0);
  }

  TList* primitives = gc->GetListOfPrimitives();

  TIter next(primitives);
  TObject* obj;
  std::vector<TObject*> seen;

  while ((obj = next())) {
    TH1* h = dynamic_cast<TH1*>(obj);
    if (!h) continue;
    // Skip the axis frame from DrawFrame, clones marked as legend-free,
    // and histos drawn more than once.
    TString name = h->GetName();
    if (name == "hframe" || name.EndsWith("_nolegend")) continue;
    if (std::find(seen.begin(), seen.end(), obj) != seen.end()) continue;
    seen.push_back(obj);

    TH1* hl = dynamic_cast<TH1*>(h->Clone());
    hl->SetDirectory(nullptr);
    hl->SetMarkerSize(legend_marker_size);

    legend->AddEntry(hl, h->GetTitle(), opt);
  }

  return legend;
}

template<typename T>
inline TLegend* build_legend(T* gc,
                             const char* opt="lpe",
                             double x1=0.7, double y1=0.7,
                             double x2=0.9, double y2=0.9,
                             int n_columns=1,
                             float margin=0.4,
                             float fill_alpha=0.0,
                             float legend_marker_size=1.2,
                             TMultiGraph* mg_original = nullptr) {

    TLegend* legend = new TLegend(x1, y1, x2, y2);

    legend->SetFillStyle(fill_alpha > 0.0 ? 1001 : 0);
    legend->SetBorderSize(0);
    legend->SetTextSize(label_font_size);
    legend->SetTextFont(font);
    legend->SetNColumns(n_columns);
    legend->SetEntrySeparation(0.2);
    legend->SetMargin(margin);

    if (fill_alpha > 0.0)
        legend->SetFillColorAlpha(kWhite, fill_alpha);

    // TMultiGraph* mg = dynamic_cast<TMultiGraph*>(gc);
    // Clone the TMultiGraph to avoid modifying the original one
    TMultiGraph* mg = dynamic_cast<TMultiGraph*>(mg_original);

    if (mg) {
        TList* graphs = mg->GetListOfGraphs();

        TIter next(graphs);
        TObject* obj;

        while ((obj = next())) {

            TGraph* g = dynamic_cast<TGraph*>(obj);
            if (!g) continue;

            TGraph* gl = dynamic_cast<TGraph*>(g->Clone());

            gl->SetMarkerSize(legend_marker_size);

            legend->AddEntry(gl, g->GetTitle(), opt);
        }
    }

    return legend;
}

inline void RemoveLegendEntries(TLegend* legend, const std::vector<int>& indices){
  // Indices refer to the entries as they were added, ignoring a header row.
  // Remove from the highest index down so earlier removals don't shift later ones.
  auto entries = legend->GetListOfPrimitives();
  int offset = 0;
  auto first = dynamic_cast<TLegendEntry*>(entries->First());
  if (first && TString(first->GetOption()).Contains("h")) offset = 1;

  std::vector<int> sorted(indices);
  std::sort(sorted.begin(), sorted.end(), std::greater<int>());
  sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
  for (int index : sorted) {
    TObject* entry = entries->At(index + offset);
    if (entry) entries->Remove(entry);
  }
}

// --- AUTOMATIC LEGEND PLACEMENT ------------------------------------
// place_legend() sizes a legend from its entries (the text size is never
// changed) and puts it in the corner of the plotting frame that covers the
// fewest data points. It prints the coordinates so the same box can be
// pinned with legend_pos = "manual" over several plots.
namespace legend_auto {

struct Box { double x1, y1, x2, y2; };

inline double pad_width_px(TVirtualPad* pad)  { return pad->GetWw()*pad->GetAbsWNDC(); }
inline double pad_height_px(TVirtualPad* pad) { return pad->GetWh()*pad->GetAbsHNDC(); }

// Text height in pixels: precision-3 fonts (e.g. 133) are already in pixels,
// the others are a fraction of the smaller pad dimension.
inline double text_px(TVirtualPad* pad, Font_t text_font, Float_t size) {
  if (text_font % 10 == 3) return size;
  return size * std::min(pad_width_px(pad), pad_height_px(pad));
}

inline double label_width_px(TVirtualPad* pad, const char* label, Font_t text_font, Float_t size) {
  TVirtualPad* saved = gPad;
  pad->cd();
  TLatex t(0., 0., label);
  t.SetTextFont(text_font);
  t.SetTextSize(size);
  UInt_t w = 0, h = 0;
  t.GetBoundingBox(w, h);
  if (saved) saved->cd();
  return w;
}

// User coordinates -> pad NDC (log axes handled by XtoPad / YtoPad)
inline bool to_ndc(TVirtualPad* pad, double x, double y, double& u, double& v) {
  u = (pad->XtoPad(x) - pad->GetX1()) / (pad->GetX2() - pad->GetX1());
  v = (pad->YtoPad(y) - pad->GetY1()) / (pad->GetY2() - pad->GetY1());
  return std::isfinite(u) && std::isfinite(v);
}

// What the legend should not cover, in pad NDC
struct Obstacles {
  std::vector<std::pair<double, double>> points;   // graph points, error ends, line samples
  std::vector<Box> columns;                        // histogram bins, from frame bottom to bin top
  std::vector<Box> boxes;                          // stat boxes, other legends, text
};

inline void add_graph(TVirtualPad* pad, TGraph* g, Obstacles& obs) {
  double pu = 0., pv = 0.;
  bool has_prev = false;
  for (int i = 0; i < g->GetN(); i++) {
    const double x = g->GetX()[i], y = g->GetY()[i];
    double u, v;
    if (!to_ndc(pad, x, y, u, v)) { has_prev = false; continue; }
    obs.points.emplace_back(u, v);
    // error bar ends
    const double el = std::max(0., g->GetErrorYlow(i)), eh = std::max(0., g->GetErrorYhigh(i));
    double eu, ev;
    if (el > 0. && to_ndc(pad, x, y - el, eu, ev)) obs.points.emplace_back(eu, ev);
    if (eh > 0. && to_ndc(pad, x, y + eh, eu, ev)) obs.points.emplace_back(eu, ev);
    // the line between consecutive points
    if (has_prev) {
      const int n_samples = 10;
      for (int k = 1; k < n_samples; k++) {
        const double t = double(k)/n_samples;
        obs.points.emplace_back(pu + t*(u - pu), pv + t*(v - pv));
      }
    }
    pu = u; pv = v; has_prev = true;
  }
}

inline void add_histo(TVirtualPad* pad, TH1* h, Obstacles& obs) {
  const TAxis* ax = h->GetXaxis();
  const double bottom = pad->GetBottomMargin();
  for (int b = ax->GetFirst(); b <= ax->GetLast(); b++) {
    const double top = h->GetBinContent(b) + h->GetBinError(b);
    double u1, u2, v, dummy;
    if (!to_ndc(pad, ax->GetBinLowEdge(b), top, u1, v)) continue;
    if (!to_ndc(pad, ax->GetBinUpEdge(b), top, u2, dummy)) continue;
    obs.columns.push_back({u1, bottom, u2, v});
  }
}

inline void collect(TVirtualPad* pad, TObject* legend, Obstacles& obs) {
  TIter next(pad->GetListOfPrimitives());
  while (TObject* obj = next()) {
    if (obj == legend) continue;
    if (auto* mg = dynamic_cast<TMultiGraph*>(obj)) {
      TIter next_g(mg->GetListOfGraphs());
      while (TObject* g = next_g()) add_graph(pad, static_cast<TGraph*>(g), obs);
    }
    else if (auto* g = dynamic_cast<TGraph*>(obj)) add_graph(pad, g, obs);
    else if (auto* eff = dynamic_cast<TEfficiency*>(obj)) {
      if (auto* pg = eff->GetPaintedGraph()) add_graph(pad, pg, obs);
    }
    else if (auto* h = dynamic_cast<TH1*>(obj)) {
      if (h->GetDimension() == 1 && TString(h->GetName()) != "hframe") add_histo(pad, h, obs);
    }
    else if (auto* pave = dynamic_cast<TPave*>(obj)) {
      obs.boxes.push_back({pave->GetX1NDC(), pave->GetY1NDC(), pave->GetX2NDC(), pave->GetY2NDC()});
    }
    else if (auto* txt = dynamic_cast<TLatex*>(obj)) {
      double u = txt->GetX(), v = txt->GetY();
      if (txt->TestBit(TLatex::kTextNDC) || to_ndc(pad, txt->GetX(), txt->GetY(), u, v))
        obs.boxes.push_back({u - 0.01, v - 0.01, u + 0.01, v + 0.01});
    }
  }
}

inline bool overlaps(const Box& a, const Box& b) {
  return a.x1 < b.x2 && b.x1 < a.x2 && a.y1 < b.y2 && b.y1 < a.y2;
}

// Data points under the box (stat boxes and text count as 1000)
inline int score(const Box& box, const Obstacles& obs) {
  const double pad = 0.01; // keep a small gap around the data
  const Box b{box.x1 - pad, box.y1 - pad, box.x2 + pad, box.y2 + pad};
  int n = 0;
  for (const auto& p : obs.points)
    if (p.first > b.x1 && p.first < b.x2 && p.second > b.y1 && p.second < b.y2) n++;
  for (const auto& c : obs.columns) if (overlaps(b, c)) n += 3;
  for (const auto& o : obs.boxes)   if (overlaps(b, o)) n += 1000;
  return n;
}

} // namespace legend_auto

/// pos: "auto" (best corner), "tr", "tl", "tc", "br", "bl", "bc" (that
/// corner, size from the entries), or "manual" (leave the legend as built).
/// Call after the data, stat box and tags are drawn, before legend->Draw().
inline void place_legend(TLegend* legend, TVirtualPad* pad, const std::string& pos = "auto",
                         double row_spacing = 1.2) {
  using namespace legend_auto;
  if (pos == "manual") return;

  pad->Modified();
  if (pad->GetCanvas()) pad->GetCanvas()->Update(); // sets ranges and creates the stat box

  // --- Size from the entries, text size fixed
  const Font_t text_font = legend->GetTextFont();
  const Float_t size = legend->GetTextSize();
  const double tpx = text_px(pad, text_font, size);
  const int ncol = std::max(1, legend->GetNColumns());

  int n_entries = 0;
  bool has_header = false;
  double max_label = 0., header_label = 0.;
  TIter next(legend->GetListOfPrimitives());
  while (auto* entry = static_cast<TLegendEntry*>(next())) {
    const double w = label_width_px(pad, entry->GetLabel(), text_font, size);
    if (TString(entry->GetOption()).Contains("h")) { has_header = true; header_label = w; }
    else { n_entries++; max_label = std::max(max_label, w); }
  }
  if (n_entries == 0 && !has_header) return;

  const int n_rows = (n_entries + ncol - 1)/ncol + (has_header ? 1 : 0);
  const double column_px = max_label/(1. - legend->GetMargin()) + 0.9*tpx;
  const double w = std::max(ncol*column_px, header_label + tpx) / pad_width_px(pad);
  const double h = n_rows * row_spacing * tpx / pad_height_px(pad);

  // --- Candidate corners inside the plotting frame
  const double fx1 = pad->GetLeftMargin(),   fx2 = 1. - pad->GetRightMargin();
  const double fy1 = pad->GetBottomMargin(), fy2 = 1. - pad->GetTopMargin();
  const double ix = 0.02*(fx2 - fx1), iy = 0.03*(fy2 - fy1);
  const double xc = 0.5*(fx1 + fx2 - w);
  const std::vector<std::pair<std::string, Box>> corners = {
    {"tr", {fx2 - ix - w, fy2 - iy - h, fx2 - ix,     fy2 - iy}},
    {"tl", {fx1 + ix,     fy2 - iy - h, fx1 + ix + w, fy2 - iy}},
    {"tc", {xc,           fy2 - iy - h, xc + w,       fy2 - iy}},
    {"br", {fx2 - ix - w, fy1 + iy,     fx2 - ix,     fy1 + iy + h}},
    {"bl", {fx1 + ix,     fy1 + iy,     fx1 + ix + w, fy1 + iy + h}},
    {"bc", {xc,           fy1 + iy,     xc + w,       fy1 + iy + h}},
  };
  const std::map<std::string, std::string> names = {
    {"tr", "top-right"}, {"tl", "top-left"}, {"tc", "top-centre"},
    {"br", "bottom-right"}, {"bl", "bottom-left"}, {"bc", "bottom-centre"}};

  Obstacles obs;
  collect(pad, legend, obs);

  // First corner with the lowest score wins, so the order above is the preference
  std::string best_name;
  Box best{};
  int best_score = -1;
  for (const auto& [name, box] : corners) {
    if (pos != "auto" && pos != name) continue;
    const int s = score(box, obs);
    if (best_score < 0 || s < best_score) { best_score = s; best = box; best_name = name; }
  }
  if (best_score < 0) {
    std::cout << "[legend] unknown legend_pos \"" << pos << "\", legend left as built" << std::endl;
    return;
  }

  // Round to the printed precision, so pinning the printed values gives the same plot
  for (double* c : {&best.x1, &best.y1, &best.x2, &best.y2}) *c = std::round(*c*1000.)/1000.;

  // Before its first paint a TPave reads its NDC box from X1..Y2
  legend->SetX1(best.x1);    legend->SetY1(best.y1);
  legend->SetX2(best.x2);    legend->SetY2(best.y2);
  legend->SetX1NDC(best.x1); legend->SetY1NDC(best.y1);
  legend->SetX2NDC(best.x2); legend->SetY2NDC(best.y2);

  std::printf("[legend] placed %s (%d data points under it). To keep it fixed:\n",
              names.at(best_name).c_str(), best_score);
  std::printf("  legend_pos = \"manual\";\n");
  std::printf("  legend_x1 = %.3f; legend_y1 = %.3f; legend_x2 = %.3f; legend_y2 = %.3f;\n",
              best.x1, best.y1, best.x2, best.y2);
  if (best_score > 0)
    std::printf("[legend] WARNING: no free corner, the legend covers data. Change the axis ranges.\n");
}
