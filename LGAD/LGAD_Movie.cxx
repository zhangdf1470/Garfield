#include <iostream>
#include <string>
#include <fstream>
#include <format>
#include <vector>

#include "Garfield/AvalancheMC.hh"
#include "Garfield/ComponentAnalyticField.hh"
#include "Garfield/ComponentTcad2d.hh"
#include "Garfield/ComponentUser.hh"
#include "Garfield/MediumSilicon.hh"
//#include "Garfield/AvalancheMicroscopic.hh"
#include "Garfield/Random.hh"
#include "Garfield/Sensor.hh"
#include "Garfield/TrackHeed.hh"
#include "Garfield/ViewDrift.hh"
#include "Garfield/ViewSignal.hh"
#include "Garfield/ViewMedium.hh"
#include "Garfield/ViewField.hh"

#include "TApplication.h"
#include "TCanvas.h"
#include "TPad.h"
#include "TH1F.h"
#include "TF2.h"
#include "TROOT.h"
#include "TFile.h"
#include "TSystem.h"
#include "TStopwatch.h"
#include "TLegend.h"
#include "TLatex.h"
#include "TVectorF.h"
#include "TGraph.h"

#include "atlasrootstyle/AtlasStyle.C"

using namespace Garfield;

using namespace std;

int main(int argc, char* argv[]) 
{
  TStopwatch watch ;
  watch.Start() ;

  // arguments
  string outPath = "./output/" ;
  string outFileName = "test_movie" ;
  float time = 2. ; // ns
  float tstep = 0.02 ; // ns
  float hitposition = 20.e-4 ;
  float driftstep = 0.5e-4 ;

  for (int i = 1; i < argc; ++i)
  {
    string arg = argv[i];
    if ((arg == "-h") || (arg == "--help"))
    {
      cout<<"Help:"<<endl ;
      cout<<"./lgad "<<endl ;
      cout<<"--outPath "<<endl ;
      cout<<"--outFileName "<<endl ;
      cout<<"--time "<<endl ;
      cout<<"--tstep "<<endl ;
      cout<<"--hitposition "<<endl ;
      cout<<"--driftstep "<<endl ;
      return 0;
    } else if (arg == "--outPath")
    {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        outPath = arg;
      }
    } else if (arg == "--outFileName") {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        outFileName = arg;
      }
    } else if (arg == "--time") {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        time = stof(arg);
      }
    } else if (arg == "--tstep") {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        tstep = stof(arg);
      }
    } else if (arg == "--hitposition") {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        hitposition = stof(arg);
      }
    } else if (arg == "--driftstep") {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        driftstep = stof(arg);
      }
    } else {
      cout<<""<<endl ;
    }
  }

  if(gSystem->AccessPathName(outPath.c_str()))
    gSystem->Exec(("mkdir -p "+outPath).c_str()) ;

  SetAtlasStyle();
  gStyle->SetPalette(kCMYK) ;

  // pad size
  constexpr double padsize = 0.1 ; // cm

  // Define the medium.
  MediumSilicon silicon;
  // Set the temperature [K]., Room Temperature
  silicon.SetTemperature(293);

  // Import a two-dimensional TCAD field map.
  ComponentTcad2d fm;
  // Load the mesh (.grd file) and electric field (.dat).
  fm.Initialise("input/LGAD_GL1.45e13_190keV_T293_Qot0_Qit1e11_UniBo_REV_IV_350V.grd", "input/LGAD_GL1.45e13_190keV_T293_Qot0_Qit1e11_UniBo_REV_IV_350V.dat");
  //fm.PrintRegions();

  fm.SetRangeZ(0, padsize);

  double xmin = 0 ;
  double xmax = 0 ;
  double ymin = 0 ;
  double ymax = 0 ;
  double zmin = 0 ;
  double zmax = 0 ;
  fm.GetBoundingBox(xmin, ymin, zmin, xmax, ymax, zmax) ;
  // Sensor thickness [cm]
  double thickness = xmax-xmin;

  // Associate the silicon regions in the field map with a medium object.
  fm.SetMedium("Silicon", &silicon);

  // readout electrode
  string readout_electrode = "front" ;

  // Make a component with analytic weighting field for a strip or pixel.
  ComponentAnalyticField wField;
  wField.SetMedium(&silicon);
  wField.AddPlaneX(0, 350, readout_electrode);
  wField.AddPlaneX(xmax, 0, "back");

  // Create a sensor
  Sensor sensor;
  sensor.AddComponent(&fm);
  sensor.AddElectrode(&wField, readout_electrode);
  sensor.AddElectrode(&wField, "back");

  // Set the time bins.
  const double tmin =  0.; // ns
  //const double tstep = 0.05 ;
  const unsigned int nTimeBins = int(time/tstep) ;
  sensor.SetTimeWindow(tmin, tstep, nTimeBins);

  // define the priminary ionization and particle
  TrackHeed track(&sensor);
  // Set the particle type and momentum [eV/c].
  track.SetParticle("electron");
  track.SetMomentum(5.e9);

  // AvalancheMC for electrons and holes transport.
  AvalancheMC drift(&sensor);
  // Use steps of 1 micron. or 0.5 um
  drift.SetDistanceSteps(driftstep);

  // Plot drift line
  ViewDrift* driftView = new ViewDrift();
  driftView->SetArea(0, ymin, 45e-4, 40.e-4);
  //driftView->SetArea(0, 0, thickness, 40.e-4);

  track.EnablePlotting(driftView);
  drift.EnablePlotting(driftView);

  // Reset the signal.
  driftView->Clear();
  sensor.ClearSignal();

  gStyle->SetOptStat(0);
  gStyle->SetGridColor(0) ;
  gStyle->SetGridStyle(3) ;
  TCanvas* drift_canvas = new TCanvas("drift_canvas", "", 800, 600);
  drift_canvas->SetGrid(0, 0) ;
  TCanvas* signal_canvas = new TCanvas("signal_canvas", "", 800, 600);
  signal_canvas->SetGrid(0, 0) ;
  driftView->SetCanvas(drift_canvas);
  //signalView->SetCanvas(signal_canvas);

  track.NewTrack(xmax-2e-4, hitposition, 0.5*padsize, 0, -1, 0, 0);

  // Retrieve the clusters along the track.
  for (const auto& cluster : track.GetClusters()) 
  {
    // Loop over the electrons in the cluster.
    for (const auto& electron : cluster.electrons) 
    {
      // Simulate the electron and hole drift lines.
      drift.AddElectron(electron.x, electron.y, electron.z, electron.t);
      //drift.AddHole(electron.x, electron.y, electron.z, electron.t);
    }
  }

  TFile* outFile = new TFile((outPath+"/"+outFileName+".root").c_str(), "recreate") ;
  double t0 = 0.;
  for (unsigned int itime = 0; itime < nTimeBins; ++itime) 
  {
    cout<<"Time: "<<t0<<" ns"<<endl ;
    driftView->Clear();
    drift.SetTimeWindow(t0, t0 + tstep);
    drift.ResumeAvalanche();

    vector<float> xArray_electron ;
    vector<float> yArray_electron ;
    vector<float> xArray_hole ;
    vector<float> yArray_hole ;
    for (const auto& electron : drift.GetElectrons())
    {
      xArray_electron.push_back(electron.path.back().x) ;
      yArray_electron.push_back(electron.path.back().y) ;
    }
    for (const auto& hole : drift.GetHoles())
    {
      xArray_hole.push_back(hole.path.back().x) ;
      yArray_hole.push_back(hole.path.back().y) ;
    }
    
    TGraph* gr_electron = new TGraph(xArray_electron.size(), xArray_electron.data(), yArray_electron.data()) ;
    gr_electron->SetName(("gr_electron_"+std::to_string(itime)).c_str()) ;
    gr_electron->SetTitle("Electron") ;
    gr_electron->GetXaxis()->SetTitle("x [cm]") ;
    gr_electron->GetYaxis()->SetTitle("y [cm]") ;
    gr_electron->SetMarkerColor(3) ;
    TGraph* gr_hole = new TGraph(xArray_hole.size(), xArray_hole.data(), yArray_hole.data()) ;
    gr_hole->SetName(("gr_hole_"+std::to_string(itime)).c_str()) ;
    gr_hole->SetTitle("Hole") ;
    gr_hole->GetXaxis()->SetTitle("x [cm]") ;
    gr_hole->GetYaxis()->SetTitle("y [cm]") ;
    gr_hole->SetMarkerColor(2) ;
    // save graph
    if(xArray_electron.size()>0)
      gr_electron->Write() ;
    if(xArray_hole.size()>0)
      gr_hole->Write() ;

    if(xArray_electron.size()==0 && xArray_hole.size()==0)
      break ;

    driftView->Plot2d(true, true);
    //signalView->PlotSignal(readout_electrode, "tei");
    
    // get current and fill histogram
    //sensor.GetTimeWindow(t0, tstep, nBins);
    TH1F* h_totalcurrent = new TH1F(("h_totalcurrent_"+std::to_string(itime)).c_str(), "Total current", nTimeBins, 0, time) ;
    h_totalcurrent->SetDirectory(0) ;
    h_totalcurrent->GetXaxis()->SetTitle("Time [ns]") ;
    h_totalcurrent->GetYaxis()->SetTitle("Current [#muA]") ;
    h_totalcurrent->SetLineColor(1) ;
    h_totalcurrent->SetLineWidth(2) ;
    h_totalcurrent->SetMarkerColor(1) ;
    TH1F* h_ecurrent = new TH1F(("h_ecurrent_"+std::to_string(itime)).c_str(), "Electron induced current", nTimeBins, 0, time) ;
    h_ecurrent->SetDirectory(0) ;
    h_ecurrent->GetXaxis()->SetTitle("Time [ns]") ;
    h_ecurrent->GetYaxis()->SetTitle("Current [#muA]") ;
    h_ecurrent->SetLineColor(3) ;
    h_ecurrent->SetLineWidth(2) ;
    h_ecurrent->SetMarkerColor(3) ;
    TH1F* h_hcurrent = new TH1F(("h_hcurrent_"+std::to_string(itime)).c_str(), "Hole induced current", nTimeBins, 0, time) ;
    h_hcurrent->SetDirectory(0) ;
    h_hcurrent->GetXaxis()->SetTitle("Time [ns]") ;
    h_hcurrent->GetYaxis()->SetTitle("Current [#muA]") ;
    h_hcurrent->SetLineColor(2) ;
    h_hcurrent->SetLineWidth(2) ;
    h_hcurrent->SetMarkerColor(2) ;
    for (unsigned int ibin = 0; ibin <= itime; ++ibin) 
    {
      const double sig = sensor.GetSignal(readout_electrode, ibin);
      if (std::isnan(sig)) continue;
      h_totalcurrent->SetBinContent(ibin+1, sig);
      h_totalcurrent->SetBinError(ibin+1, 0);
    }
    for (unsigned int ibin = 0; ibin <= itime; ++ibin) 
    {
      const double sig = sensor.GetElectronSignal(readout_electrode, ibin);
      if (std::isnan(sig)) continue;
      h_ecurrent->SetBinContent(ibin+1, sig);
      h_ecurrent->SetBinError(ibin+1, 0);
    }
    for (unsigned int ibin = 0; ibin <= itime; ++ibin) 
    {
      const double sig = sensor.GetIonSignal(readout_electrode, ibin);
      if (std::isnan(sig)) continue;
      h_hcurrent->SetBinContent(ibin+1, sig);
      h_hcurrent->SetBinError(ibin+1, 0);
    }
    h_totalcurrent->Scale(-1) ;
    h_ecurrent->Scale(-1) ;
    h_hcurrent->Scale(-1) ;
    h_totalcurrent->GetYaxis()->SetRangeUser(0, 10) ;
    h_ecurrent->GetYaxis()->SetRangeUser(0, 10) ;
    h_hcurrent->GetYaxis()->SetRangeUser(0, 10) ;

    gSystem->ProcessEvents();

    TLegend* legend = new TLegend(0.5,0.92-0.06*3,0.9,0.92) ;
    legend->SetTextSize(0.04) ;
    legend->SetFillStyle(0) ;
    legend->SetShadowColor(0) ;
    legend->SetBorderSize(0) ;
    legend->AddEntry(h_totalcurrent, "Total current", "l") ;
    legend->AddEntry(h_ecurrent, "Electron induced current", "l") ;
    legend->AddEntry(h_hcurrent, "Hole induced current", "l") ;

    TLatex* latex_time = new TLatex() ;
    latex_time->SetNDC() ;
    latex_time->SetTextSize(0.04) ;

    TLatex* latex_electron = new TLatex() ;
    latex_electron->SetNDC() ;
    latex_electron->SetTextSize(0.04) ;
    latex_electron->SetTextColor(3) ;
    TLatex* latex_hole = new TLatex() ;
    latex_hole->SetNDC() ;
    latex_hole->SetTextSize(0.04) ;
    latex_hole->SetTextColor(2) ;

    if (itime==0)
    {
      drift_canvas->cd() ;
      latex_time->DrawLatex(0.2,  0.88, std::format("t={:.2f} ns",t0).c_str()) ;
      latex_electron->DrawLatex(0.7,  0.88, "Electron") ;
      latex_hole->DrawLatex(0.7,  0.8, "Hole") ;
      drift_canvas->Print((outPath+"/"+outFileName+"_Drift.gif").c_str());
      signal_canvas->cd() ;
      h_totalcurrent->Draw("p") ;
      h_ecurrent->Draw("p same") ;
      h_hcurrent->Draw("p same") ;
      latex_time->DrawLatex(0.2,  0.88, std::format("t={:.2f} ns",t0).c_str()) ;
      legend->Draw("same") ;
      signal_canvas->Print((outPath+"/"+outFileName+"_Current.gif").c_str());
    }
    else if (itime == nTimeBins - 1) 
    {
      drift_canvas->cd() ;
      latex_time->DrawLatex(0.2,  0.88, std::format("t={:.2f} ns",t0).c_str()) ;
      latex_electron->DrawLatex(0.7,  0.88, "Electron") ;
      latex_hole->DrawLatex(0.7,  0.8, "Hole") ;
      drift_canvas->Print((outPath+"/"+outFileName+"_Drift.gif++").c_str());
      signal_canvas->cd() ;
      h_totalcurrent->Draw("p") ;
      h_ecurrent->Draw("p same") ;
      h_hcurrent->Draw("p same") ;
      latex_time->DrawLatex(0.2,  0.88, std::format("t={:.2f} ns",t0).c_str()) ;
      legend->Draw("same") ;
      signal_canvas->Print((outPath+"/"+outFileName+"_Current.gif++").c_str());
    } 
    else 
    {
      drift_canvas->cd() ;
      latex_time->DrawLatex(0.2,  0.88, std::format("t={:.2f} ns",t0).c_str()) ;
      latex_electron->DrawLatex(0.7,  0.88, "Electron") ;
      latex_hole->DrawLatex(0.7,  0.8, "Hole") ;
      drift_canvas->Print((outPath+"/"+outFileName+"_Drift.gif+20").c_str());
      signal_canvas->cd() ;
      h_totalcurrent->Draw("p") ;
      h_ecurrent->Draw("p same") ;
      h_hcurrent->Draw("p same") ;
      latex_time->DrawLatex(0.2,  0.88, std::format("t={:.2f} ns",t0).c_str()) ;
      legend->Draw("same") ;
      signal_canvas->Print((outPath+"/"+outFileName+"_Current.gif+20").c_str());
    }
    delete latex_time ;
    delete latex_electron ;
    delete latex_hole ;
    delete legend ;

    t0 += tstep;

    // save histogram
    h_totalcurrent->Write() ;
    h_ecurrent->Write() ;
    h_hcurrent->Write() ;
  }
  //save the time
  TVectorF* TVectorF_Time = new TVectorF(2) ;
  (*TVectorF_Time)[0] = time ; 
  (*TVectorF_Time)[1] = tstep ;
  TVectorF_Time->Write("Time") ;
  outFile->Close() ;

  watch.Stop() ;
  watch.Print() ;

  cout<<"Done."<<endl ;
  return 0 ;
}
