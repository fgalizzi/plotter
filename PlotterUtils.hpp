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

// Create Warmo<->Cold Palettes according to DUNE's kOIBlue and kOIRedPurple
inline std::vector<Int_t> createColdToWarmPalette(Int_t nSteps) {
    std::vector<Int_t> coldToWarmColors;

    // Define color stops (approximate cold to warm sequence)
    const Int_t nStops = 5;
    Double_t stops[nStops]   = {0.0, 0.25, 0.5, 0.75, 1.0};  // Equal-ish spread

    Double_t red[nStops]     = {0.00, 0.35, 0.95, 0.90, 0.80};
    Double_t green[nStops]   = {0.45, 0.70, 0.90, 0.60, 0.40};
    Double_t blue[nStops]    = {0.70, 0.90, 0.25, 0.00, 0.00};

    // Generate gradient color table
    Int_t firstIndex = TColor::CreateGradientColorTable(nStops, stops, red, green, blue, nSteps);

    // Fill the vector with color indices
    for (int i = 0; i < nSteps; ++i) {
        coldToWarmColors.push_back(firstIndex + i);
    }

    return coldToWarmColors;
}

inline std::vector<Int_t> createWarmToColdPalette(Int_t nSteps){
    std::vector<Int_t> warmToColdColors;

    // Define color stops (approximate warm to cold sequence)
    const Int_t nStops = 5;
    Double_t stops[nStops]   = {0.0, 0.20, 0.45, 0.75, 1.0};  // Equal-ish spread

    Double_t red[nStops]     = {0.80, 0.90, 0.95, 0.35, 0.00};
    Double_t green[nStops]   = {0.40, 0.60, 0.90, 0.70, 0.45};
    Double_t blue[nStops]    = {0.00, 0.00, 0.25, 0.90, 0.70};

    // Generate gradient color table
    Int_t firstIndex = TColor::CreateGradientColorTable(nStops, stops, red, green, blue, nSteps);

    // Fill the vector with color indices
    for (int i = 0; i < nSteps; ++i) {
        warmToColdColors.push_back(firstIndex + i);
    }

    return warmToColdColors;
}

inline std::vector<Int_t> set_palette(std::string palette = "Default", int n_colors = 0) {
  if (palette == "ColdToWarm") {
    return createColdToWarmPalette(n_colors);
  } else if (palette == "WarmToCold") {
    return createWarmToColdPalette(n_colors);
  } else if (palette == "DuneWhite"){
    std::vector<Int_t> dune_white_colors;
    for (const auto& color : TColor_listw) {
      dune_white_colors.push_back(color.GetNumber());
    }
    return dune_white_colors;
  } else if (palette == "fit") {
    return {kBlack, kRed};
  } else {
    std::vector<Int_t> default_colors;
    for (const auto& color : TColor_list) {
      default_colors.push_back(color.GetNumber());
    }
    return default_colors;
  }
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
// Returns a clone of g with the y values (and y errors) rolled so that the
// maximum sits at max_position_percentage of the points.
template<typename T>
T* g_allign_maximum(T* g, double max_position_percentage){
  const int n = g->GetN();
  if (n == 0) return g;

  T* g2 = static_cast<T*>(g->Clone());
  const double* y = g2->GetY();
  const int max_index = std::distance(y, std::max_element(y, y + n));
  const int roll = -max_index + int(max_position_percentage*double(n));

  auto roll_array = [&](double* a){
    if (!a) return;
    std::vector<double> v(a, a + n);
    vector_roll(v, roll);
    std::copy(v.begin(), v.end(), a);
  };
  roll_array(g2->GetY());
  roll_array(g2->GetEY());
  roll_array(g2->GetEYlow());
  roll_array(g2->GetEYhigh());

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
