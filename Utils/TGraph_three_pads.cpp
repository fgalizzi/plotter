#include "TFile.h"
#include "TCanvas.h"
#include "TPad.h"
#include "TGraph.h"
#include "TH1.h"
#include "TAxis.h"
#include "TLegend.h"
#include "TStyle.h"
#include "TString.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <memory>

#include "PlotterUtils.hpp"

// --- Input and plot settings --------------------------------------
constexpr int n_pads = 3;
TString root_file = "./projects/Thesis/data/Chapter3/sum_template.root";
std::array<TString, n_pads> tgraph_names = {
    "g_sum_template;1", "g_xcorr_input;1", "g_xcorr_output;1"
}; // Also accepts "directory/graph;1".
std::array<TString, n_pads> tgraph_titles = {
    "Raw waveform", "Self-trigger input", "Self-trigger output"
}; // Legend labels; empty string uses the original graph title.
TString canvas_name = "./projects/Thesis/plots/Chapter3/three_graphs";
TString title_x = "Time [#mus]";
std::array<TString, n_pads> title_y = {
    "Amplitude [ADC]", "Amplitude [ADC]", "x-corr score"
};

// (0,0) means automatic; otherwise both limits are used.
// The x range is shared; automatic range covers all three graphs.
double x_axis_low = 0., x_axis_up = 0.;
std::array<double, n_pads> y_axis_low = {0., 0., 0.};
std::array<double, n_pads> y_axis_up  = {0., 0., 0.};

// Canvas dimensions, margins, font sizes, offsets and line_width are
// declared in PlotterUtils.hpp and configured inside the function below.
double pad_gap = 0.025; // Fraction of the FULL canvas height.
bool grid_h = true, grid_v = true;
std::string palette = "";

// No 'A': axes are supplied by DrawFrame. Use "LP" for lines/points,
// "L" for lines, or "P" for points and default graph error bars.
TString draw_option = "l";
std::array<int, n_pads> color_indices = {0, 1, 2};
std::array<int, n_pads> marker_styles = {21, 21, 21};
int line_style = 1;
double marker_size = 0.9;

bool show_legend = true;
TString entry_opt = "p";
// Positions are fractions of each pad's plotting rectangle, so the
// legends remain aligned even though the bottom pad is taller.
std::array<double, n_pads> legend_x1 = {0.64, 0.64, 0.64};
std::array<double, n_pads> legend_x2 = {0.82, 0.82, 0.82};
std::array<double, n_pads> legend_y1 = {0.72, 0.72, 0.72};
std::array<double, n_pads> legend_y2 = {0.95, 0.95, 0.95};
double legend_fill_alpha = 0.;

bool save_canvas = false;
TString output_file = "./projects/Thesis/plots/Chapter3/three_graphs.pdf";

void TGraph_three_pads()
{
    // Assign the variables already declared in PlotterUtils.hpp.
    // Font 133 is the pixel-size version of your font 132.
    canvas_width = 1800;
    canvas_height = 1100;
    canvas_left_margin = 0.07;
    canvas_right_margin = 0.04;
    canvas_top_margin = 0.025;
    canvas_bottom_margin = 0.11;
    font = 133;
    title_font_size = 32;
    label_font_size = 28;
    title_offset_x = 1.15;
    title_offset_y = 1.65;
    label_offset_x = 0.01;
    label_offset_y = 0.01;
    line_width = 2;
    SetMyStyle();
    const auto color_list = set_palette(palette, n_pads);
    std::array<int, n_pads> colors;
    for (int i = 0; i < n_pads; ++i)
        colors[i] = color_indices[i] < 0 ? kBlack
                  : color_list.at(color_indices[i] % color_list.size());
    gStyle->SetOptStat(0);
    gStyle->SetOptTitle(0);

    std::unique_ptr<TFile> input(TFile::Open(root_file, "READ"));
    if (!input || input->IsZombie()) {
        std::cerr << "Cannot open " << root_file << '\n';
        return;
    }
    std::array<std::unique_ptr<TGraph>, n_pads> graphs;
    std::array<double, n_pads> ymin, ymax;
    double xmin = 0., xmax = 0.;
    for (int i = 0; i < n_pads; ++i) {
        TGraph* source = nullptr;
        input->GetObject(tgraph_names[i], source);
        if (!source || source->GetN() == 0) {
            std::cerr << "Missing, empty or non-TGraph object: "
                      << tgraph_names[i] << '\n';
            return;
        }
        // Clone preserves TGraphErrors / TGraphAsymmErrors and separates
        // the displayed data from the input file.
        graphs[i].reset(static_cast<TGraph*>(source->Clone()));
        double lo, hi;
        graphs[i]->ComputeRange(lo, ymin[i], hi, ymax[i]);
        if (!std::isfinite(lo) || !std::isfinite(hi) ||
            !std::isfinite(ymin[i]) || !std::isfinite(ymax[i])) {
            std::cerr << "Non-finite range in " << tgraph_names[i] << '\n';
            return;
        }
        xmin = i == 0 ? lo : std::min(xmin, lo);
        xmax = i == 0 ? hi : std::max(xmax, hi);
        if (y_axis_low[i] != 0. || y_axis_up[i] != 0.) {
            ymin[i] = y_axis_low[i]; ymax[i] = y_axis_up[i];
        } else {
            const double span = ymax[i] - ymin[i];
            const double padding = span > 0. ? 0.08*span
                                             : 0.08*std::max(1., std::abs(ymin[i]));
            ymin[i] -= padding; ymax[i] += padding;
        }
        if (!(ymax[i] > ymin[i])) {
            std::cerr << "Invalid y range in pad " << i << '\n';
            return;
        }
    }
    input.reset();
    if (x_axis_low != 0. || x_axis_up != 0.) {
        xmin = x_axis_low; xmax = x_axis_up;
    } else {
        const double padding = xmax > xmin ? 0.02*(xmax-xmin)
                                          : 0.05*std::max(1., std::abs(xmin));
        xmin -= padding; xmax += padding;
    }
    const double plot_height = (1.-canvas_top_margin-canvas_bottom_margin-2.*pad_gap)/3.;
    if (!(xmax > xmin) || plot_height <= 0. || canvas_top_margin < 0. ||
        canvas_bottom_margin < 0. || pad_gap < 0. || canvas_left_margin < 0. ||
        canvas_right_margin < 0. || canvas_left_margin+canvas_right_margin >= 1.) {
        std::cerr << "Invalid x range or pad margins.\n";
        return;
    }

    auto* canvas = new TCanvas(canvas_name, canvas_name, 0, 0,
                               canvas_width, canvas_height);
    canvas->SetFillColor(kWhite);
    std::array<TPad*, n_pads> pads{};
    double upper_edge = 1.;
    for (int i = 0; i < n_pads; ++i) {
        const bool bottom = i == n_pads-1;
        const double top = i == 0 ? canvas_top_margin : pad_gap/2.;
        const double below = bottom ? canvas_bottom_margin : pad_gap/2.;
        const double height = plot_height+top+below;
        canvas->cd();
        // Pin the last boundary to zero to avoid negative round-off.
        const double lower_edge = bottom ? 0. : upper_edge-height;
        auto* pad = new TPad(TString::Format("three_graphs_pad%d", i),
                             "", 0., lower_edge, 1., upper_edge);
        upper_edge = lower_edge;
        pads[i] = pad;
        pad->SetMargin(canvas_left_margin, canvas_right_margin, below/height, top/height);
        pad->SetFillColor(kWhite);
        pad->SetBorderMode(0);
        pad->SetGrid(grid_v, grid_h);
        pad->SetTicks(0, 0);
        pad->SetNumber(i+1);
        pad->Draw();
    }
    // Populate only after all three pads have been attached to the canvas.
    for (int i = 0; i < n_pads; ++i) {
        auto* pad = pads[i];
        const bool bottom = i == n_pads-1;
        pad->cd();
        auto* frame = pad->DrawFrame(xmin, ymin[i], xmax, ymax[i]);
        auto* x = frame->GetXaxis();
        auto* y = frame->GetYaxis();
        for (auto* axis : {x, y}) {
            axis->CenterTitle();
            axis->SetTitleFont(font); axis->SetLabelFont(font);
            axis->SetTitleSize(title_font_size);
            axis->SetLabelSize(label_font_size);
        }
        x->SetTitle(bottom ? title_x.Data() : "");
        x->SetLabelSize(bottom ? label_font_size : 0.);
        x->SetTitleSize(bottom ? title_font_size : 0.);
        x->SetTitleOffset(title_offset_x);
        x->SetLabelOffset(label_offset_x);
        x->SetTickLength(0.025);
        y->SetTitle(title_y[i]);
        y->SetTitleOffset(title_offset_y);
        y->SetLabelOffset(label_offset_y);
        y->SetTickLength(0.015);
        y->SetNdivisions(505);

        // Transfer the independent clone to the pad's ownership.
        auto* graph = graphs[i].release();
        graph->SetBit(TObject::kCanDelete);
        graph->SetLineColor(colors[i]); graph->SetMarkerColor(colors[i]);
        graph->SetLineWidth(line_width); graph->SetLineStyle(line_style);
        graph->SetMarkerStyle(marker_styles[i]); graph->SetMarkerSize(marker_size);
        graph->SetFillStyle(0);
        // Draw uses gPad (set by pad->cd()); DrawClone may instead use
        // gROOT's selected pad, which can be different.
        graph->Draw(draw_option.Data());
        if (show_legend) {
            const double w = 1.-canvas_left_margin-canvas_right_margin;
            const double h = 1.-pad->GetTopMargin()-pad->GetBottomMargin();
            auto* legend = new TLegend(
                canvas_left_margin+w*legend_x1[i], pad->GetBottomMargin()+h*legend_y1[i],
                canvas_left_margin+w*legend_x2[i], pad->GetBottomMargin()+h*legend_y2[i]);
            legend->SetBorderSize(0);
            legend->SetFillColorAlpha(kWhite, legend_fill_alpha);
            legend->SetTextFont(font); legend->SetTextSize(label_font_size);
            legend->SetMargin(0.3);
            legend->AddEntry(graph, tgraph_titles[i].IsNull()
                              ? graph->GetTitle() : tgraph_titles[i].Data(), entry_opt);
            legend->SetBit(TObject::kCanDelete);
            legend->Draw();
        }
        pad->RedrawAxis();
        pad->Modified();
    }
    canvas->cd();
    canvas->Modified();
    canvas->Update();
    if (save_canvas) canvas->SaveAs(output_file);
}
