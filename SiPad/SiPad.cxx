#include <iostream>
#include <string>
#include <fstream>
#include <format>

#include "Garfield/AvalancheMC.hh"
#include "Garfield/ComponentAnalyticField.hh"
#include "Garfield/ComponentUser.hh"
#include "Garfield/MediumSilicon.hh"
#include "Garfield/Random.hh"
#include "Garfield/Sensor.hh"
#include "Garfield/TrackHeed.hh"
#include "Garfield/ViewDrift.hh"
#include "Garfield/ViewMedium.hh"
#include "Garfield/ViewField.hh"

#include "TCanvas.h"
#include "TPad.h"
#include "TH1F.h"
#include "TF2.h"
#include "TFile.h"
#include "TROOT.h"
#include "TSystem.h"
#include "TStopwatch.h"
#include "TLegend.h"
#include "TLatex.h"

#include "atlasrootstyle/AtlasStyle.C"

using namespace Garfield;

using namespace std;

int main(int argc, char* argv[]) 
{
  TStopwatch watch ;
  watch.Start() ;

  // plot style
  SetAtlasStyle();
  gStyle->SetPalette(kCMYK) ;

  // arguments
  string outPath = "./output/" ;
  string outFileName = "test" ;
  int nEvents = 1 ;
  float padsize = 0.1 ; // cm
  // Sensor thickness [cm]
  float thickness = 100.e-4 ; // cm
  float time = 10. ; // ns
  float tstep = 0.05 ; // ns
  float hitposition = 0.e-4 ; // cm
  float driftstep = 1.e-4 ; // cm
  bool plot = true ;

  for (int i = 1; i < argc; ++i)
  {
    string arg = argv[i];
    if ((arg == "-h") || (arg == "--help"))
    {
      cout<<"Help:"<<endl ;
      cout<<"./sipad "<<endl ;
      cout<<"--outPath "<<endl ;
      cout<<"--outFileName "<<endl ;
      cout<<"--nEvents "<<endl ;
      cout<<"--padsize "<<endl ;
      cout<<"--thickness "<<endl ;
      cout<<"--time "<<endl ;
      cout<<"--hitposition "<<endl ;
      cout<<"--driftstep "<<endl ;
      cout<<"--plot "<<endl ;
      return 0;
    } else if (arg == "--outPath") {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        outPath = arg;
      }
    } else if (arg == "--nEvents") {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        nEvents = stoi(arg);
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
    } else if (arg == "--padsize") {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        padsize = stof(arg);
      }
    } else if (arg == "--thickness") {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        thickness = stof(arg);
      }
    } else if (arg == "--plot") {
      if (i + 1 < argc && arg.starts_with("--"))
      { // Make sure we aren't at the end of argv!
        arg = argv[++i];
        if (arg.starts_with("--") or arg.starts_with("-"))
          continue ;
        if (arg=="false" || arg=="False" || arg=="0")
          plot = false ;
      }
    } else {
      cout<<""<<endl ;
    }
  }

  if (time<tstep)
  {
    cout<<"time step is too large!!!"<<endl ;
    return 0 ;
  }

  if(gSystem->AccessPathName(outPath.c_str()))
    gSystem->Exec(("mkdir -p "+outPath).c_str()) ;

  // outfile
  TFile* outFile = new TFile((outPath+"/"+outFileName+".root").c_str(), "recreate") ;

  // Define the medium.
  MediumSilicon silicon;
  // Set the temperature [K]., Room Temperature
  silicon.SetTemperature(293);

  /*
  // Make a plot of the drift velocities.
  TCanvas* velocity_canvas = new TCanvas("velocity_canvas", "", 800, 600);
  velocity_canvas->SetGridx() ;
  velocity_canvas->SetGridy() ;
  si.PlotVelocity("eh", velocity_canvas);
  //for(auto object: *(gPad->GetListOfPrimitives()))
  //  cout<<object->GetName()<<endl ;
  velocity_canvas->Print("output/Velocity.pdf") ;
  delete velocity_canvas ;
  */
  //-----------------------

  // define the E Field
  constexpr double vdep = -20.; // Fully Depleted Voltage
  constexpr double vbias = -50.; // Bias voltage [V]
  auto eLinear = [vbias, vdep, thickness](const double /*x*/, const double y, const double /*z*/, double& ex, double& ey, double& ez) 
  {
    // Depletion voltage [V]
    ex = ez = 0.;
    ey = (vbias - vdep) / thickness + 2 * y * vdep / (thickness * thickness);
  };

  // Make a component with linear drift field.
  ComponentUser linearField;
  linearField.SetElectricField(eLinear);
  linearField.SetArea(-0.5*padsize, 0., -0.5*padsize, 0.5*padsize, thickness, 0.5*padsize);
  linearField.SetMedium(&silicon);

  string readout_electrode = "front" ;

  // Make a component with analytic weighting field for a strip or pixel.
  ComponentAnalyticField wField;
  wField.SetMedium(&silicon);
  wField.AddPlaneY(0, vbias, "back");
  wField.AddPlaneY(thickness, 0, readout_electrode);

  // Create a sensor
  Sensor sensor;
  sensor.AddComponent(&linearField);
  sensor.AddElectrode(&wField, readout_electrode);
  sensor.AddElectrode(&wField, "back");

  // Plot the drift field
  ViewField* fieldView = new ViewField(&sensor);
  fieldView->SetArea(-0.5*padsize, 0, 0.5*padsize, thickness);
  fieldView->PlotContour("e");
  TF2* f_efield = (TF2*)gPad->GetPrimitive("f2D_0") ;
  f_efield->SetName("f_efield") ;
  outFile->cd() ;
  f_efield->Write() ;

  TCanvas* efield_canvas = new TCanvas("efield_canvas", "", 800, 600);
  if (plot) // make the plot
  {
    efield_canvas->SetGrid(0, 0) ;
    efield_canvas->SetTopMargin(0.05) ;
    efield_canvas->SetRightMargin(0.15) ;
    efield_canvas->SetBottomMargin(0.1) ;
    efield_canvas->SetLeftMargin(0.15) ;
    f_efield->GetZaxis()->SetTitle("Electric Field [V/cm]") ;
    f_efield->GetZaxis()->SetTitleOffset(1.2) ;
    //f_efield->SetContour(1000) ;
    //f_efield->Draw("COLZ") ;
    f_efield->Draw("CONT1Z") ;
    efield_canvas->Print((outPath+"/"+outFileName+"_ElectricEField.pdf").c_str()) ;
  }
  delete f_efield ;
  delete efield_canvas ;

  // Plot the weighting potential
  ViewField* wpotentialView = new ViewField(&wField);
  wpotentialView->SetArea(-0.5*padsize, 0, 0.5*padsize, thickness);
  wpotentialView->SetWeightingFieldRange(0, 1) ;
  wpotentialView->PlotContourWeightingField(readout_electrode, "v");
  TF2* f_wpotential = (TF2*)gPad->GetPrimitive("f2D_0") ;
  f_wpotential->SetName("f_wpotential") ;
  outFile->cd() ;
  f_wpotential->Write() ;

  TCanvas* wp_canvas = new TCanvas("wp_canvas", "", 800, 600);
  if (plot) // make the plot
  {
    wp_canvas->SetGrid(0, 0) ;
    wp_canvas->SetTopMargin(0.05) ;
    wp_canvas->SetRightMargin(0.15) ;
    wp_canvas->SetBottomMargin(0.1) ;
    wp_canvas->SetLeftMargin(0.15) ;
    f_wpotential->GetZaxis()->SetTitle("Weighting Potential [V]") ;
    f_wpotential->GetZaxis()->SetTitleOffset(1.2) ;
    f_wpotential->SetContour(100) ;
    //f_wpotential->Draw("COLZ") ;
    f_wpotential->Draw("CONT1Z") ;
    wp_canvas->Print((outPath+"/"+outFileName+"_WeightingPotential.pdf").c_str()) ;
  }
  delete f_wpotential ;
  delete wp_canvas ;

  // Plot the weighting field
  ViewField* wfieldView = new ViewField(&wField);
  wfieldView->SetArea(-0.5*padsize, 0, 0.5*padsize, thickness);
  wfieldView->SetWeightingFieldRange(0, 3000) ;
  wfieldView->PlotContourWeightingField(readout_electrode, "e"); // weight field
  TF2* f_wfield = (TF2*)gPad->GetPrimitive("f2D_0") ;
  f_wfield->SetName("f_wfield") ;
  outFile->cd() ;
  f_wfield->Write() ;

  TCanvas* wf_canvas = new TCanvas("wf_canvas", "", 800, 600);
  if (plot) // make the plot
  {
    wf_canvas->SetGrid(0, 0) ;
    wf_canvas->SetTopMargin(0.05) ;
    wf_canvas->SetRightMargin(0.15) ;
    wf_canvas->SetBottomMargin(0.1) ;
    wf_canvas->SetLeftMargin(0.15) ;
    f_wfield->GetZaxis()->SetTitle("Weighting Field [V/cm]") ;
    f_wfield->GetZaxis()->SetTitleOffset(1.2) ;
    f_wfield->Draw("COLZ") ;
    //f_wfield->Draw("CONT1Z") ;
    wf_canvas->Update() ;
    wf_canvas->Print((outPath+"/"+outFileName+"_WeightingField.pdf").c_str()) ;
  }
  delete f_wfield ;
  delete wf_canvas ;

  // Set the time bins.
  const double tmin =  0.; // ns
  const unsigned int nTimeBins = int(time/tstep) ;
  sensor.SetTimeWindow(tmin, tstep, nTimeBins);

  // define the priminary ionization and particle
  TrackHeed track(&sensor);
  // Set the particle type and momentum [eV/c].
  track.SetParticle("electron");
  track.SetMomentum(5.e9);

  // AvalancheMC for electrons and holes transport.
  AvalancheMC drift(&sensor);
  drift.SetDistanceSteps(driftstep);
  // Use steps of 1 micron. or 0.5 um
  //drift.SetDistanceSteps(0.5e-4);

  // Plot drift line
  ViewDrift* driftView = new ViewDrift();
  driftView->SetArea(-0.05*padsize, 0, 0.05*padsize, thickness);
  TCanvas* drift_canvas = new TCanvas("drift_canvas", "", 800, 600);
  driftView->SetCanvas(drift_canvas);
  track.EnablePlotting(driftView);

  // generate nEvents events
  for (unsigned int n = 0; n < nEvents; ++n) 
  {
    if(n%100==0)
      cout<<"Event: "<<n<<endl ;

    driftView->Clear();
    // Reset the signal.
    sensor.ClearSignal();

    // set track path
    track.NewTrack(hitposition, 0, 0, 0, 0, 1, 0);

    // Retrieve the clusters along the track.
    for (const auto& cluster : track.GetClusters()) 
    {
      // Loop over the electrons in the cluster.
      for (const auto& electron : cluster.electrons) 
      {
        // Simulate the electron and hole drift lines.
        // only part of the drift lines are draw
        drift.DisablePlotting();
        if (RndmUniform() < 0.05) drift.EnablePlotting(driftView);
        //drift.EnablePlotting(driftView);
        drift.DriftElectron(electron.x, electron.y, electron.z, electron.t);
        drift.DriftHole(electron.x, electron.y, electron.z, electron.t);
      }
    }

    // get current and fill histogram
    TH1F* h_totalcurrent = new TH1F(("h_totalcurrent_"+std::to_string(n)).c_str(), "Total curreent", nTimeBins, 0, time) ;
    h_totalcurrent->SetDirectory(0) ;
    h_totalcurrent->GetXaxis()->SetTitle("Time [ns]") ;
    h_totalcurrent->GetYaxis()->SetTitle("Current [#muA]") ;
    h_totalcurrent->SetLineColor(1) ;
    h_totalcurrent->SetMarkerColor(1) ;
    h_totalcurrent->SetLineWidth(2) ;
    TH1F* h_ecurrent = new TH1F(("h_ecurrent_"+std::to_string(n)).c_str(), "Electron induced current", nTimeBins, 0, time) ;
    h_ecurrent->SetDirectory(0) ;
    h_ecurrent->GetXaxis()->SetTitle("Time [ns]") ;
    h_ecurrent->GetYaxis()->SetTitle("Current [#muA]") ;
    h_ecurrent->SetLineColor(3) ;
    h_ecurrent->SetMarkerColor(3) ;
    h_ecurrent->SetLineWidth(2) ;
    TH1F* h_hcurrent = new TH1F(("h_hcurrent_"+std::to_string(n)).c_str(), "Hole induced current", nTimeBins, 0, time) ;
    h_hcurrent->SetDirectory(0) ;
    h_hcurrent->GetXaxis()->SetTitle("Time [ns]") ;
    h_hcurrent->GetYaxis()->SetTitle("Current [#muA]") ;
    h_hcurrent->SetLineColor(2) ;
    h_hcurrent->SetMarkerColor(2) ;
    h_hcurrent->SetLineWidth(2) ;

    for (unsigned int itime = 0; itime < nTimeBins; ++itime)
    {
      // total current
      double sig = sensor.GetSignal(readout_electrode, itime);
      if (std::isnan(sig)) continue;
      h_totalcurrent->SetBinContent(itime+1, sig);
      h_totalcurrent->SetBinError(itime+1, 0);
      // e current
      sig = sensor.GetElectronSignal(readout_electrode, itime);
      if (std::isnan(sig)) continue;
      h_ecurrent->SetBinContent(itime+1, sig);
      h_ecurrent->SetBinError(itime+1, 0);
      // h current
      sig = sensor.GetIonSignal(readout_electrode, itime);
      if (std::isnan(sig)) continue;
      h_hcurrent->SetBinContent(itime+1, sig);
      h_hcurrent->SetBinError(itime+1, 0);
    }
    h_totalcurrent->Scale(-1) ;
    h_ecurrent->Scale(-1) ;
    h_hcurrent->Scale(-1) ;

    cout<<"Charge: "<<h_totalcurrent->Integral("width")<<" fC"<<endl ;

    gStyle->SetOptStat(0);
    gStyle->SetGridColor(0) ;
    gStyle->SetGridStyle(3) ;

    // Plot the signal
    // only plot the first track
    if (plot)
    {
      // only plot the first track
      if(n==0)
      {
        TLatex* latex_totalcharge = new TLatex() ;
        latex_totalcharge->SetNDC() ;
        latex_totalcharge->SetTextSize(0.04) ;
        latex_totalcharge->SetTextColor(1) ;
        TLatex* latex_echarge = new TLatex() ;
        latex_echarge->SetNDC() ;
        latex_echarge->SetTextSize(0.04) ;
        latex_echarge->SetTextColor(3) ;
        TLatex* latex_hcharge = new TLatex() ;
        latex_hcharge->SetNDC() ;
        latex_hcharge->SetTextSize(0.04) ;
        latex_hcharge->SetTextColor(2) ;

        TCanvas* signal_canvas = new TCanvas("signal_canvas", "", 800, 600);
        signal_canvas->SetGrid(0, 0) ;
        h_totalcurrent->GetYaxis()->SetRangeUser(0, 1.5*h_totalcurrent->GetMaximum()) ;
        h_totalcurrent->Draw("hist l") ;
        h_ecurrent->Draw("hist l same") ;
        h_hcurrent->Draw("hist l same") ;
        TLegend* legend = new TLegend(0.5,0.92-0.06*3,0.9,0.92) ;
        legend->SetTextSize(0.04) ;
        legend->SetFillStyle(0) ;
        legend->SetShadowColor(0) ;
        legend->SetBorderSize(0) ;
        legend->AddEntry(h_totalcurrent, "Total current", "l") ;
        legend->AddEntry(h_ecurrent, "Electron induced current", "l") ;
        legend->AddEntry(h_hcurrent, "Hole induced current", "l") ;
        legend->Draw();
        latex_totalcharge->DrawLatex(0.2,  0.88, std::format("Total: {:.2f} fC",h_totalcurrent->Integral("width")).c_str()) ;
        latex_echarge->DrawLatex(0.2,  0.82, std::format("eCharge: {:.2f} fC",h_ecurrent->Integral("width")).c_str()) ;
        latex_hcharge->DrawLatex(0.2,  0.76, std::format("hCharge: {:.2f} fC",h_hcurrent->Integral("width")).c_str()) ;
        signal_canvas->Print((outPath+"/"+outFileName+"_Signal.pdf").c_str());
        delete signal_canvas ;

        drift_canvas->SetGrid(0, 0) ;
        driftView->Plot(true);
        drift_canvas->Update();
        gSystem->ProcessEvents();
        drift_canvas->Print((outPath+"/"+outFileName+"_DriftPath.pdf").c_str());
      }
    }
    outFile->cd() ;
    h_totalcurrent->Write();
    h_ecurrent->Write();
    h_hcurrent->Write() ;
    delete h_totalcurrent ;
    delete h_ecurrent ;
    delete h_hcurrent ;
  }
  outFile->Close() ;
  delete outFile ;

  watch.Stop() ;
  watch.Print() ;

  cout<<"Done."<<endl ;
  return 0 ;
}
