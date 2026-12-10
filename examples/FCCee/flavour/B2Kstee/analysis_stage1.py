#Mandatory: List of processes
processList = {
    'p8_ee_Zbb_ecm91_EvtGen_Bd2Kstee':{}
}

#Mandatory: Production tag when running over EDM4Hep centrally produced events, this points to the yaml files for getting sample statistics
prodTag     = "FCCee/spring2021/IDEA/"

#Optional: output directory, default is local running directory
outputDir   = "outputs/FCCee/flavour/B2Kstee/stage1"

#Optional
nCPUS       = 8
runBatch    = False
#batchQueue = "longlunch"
#compGroup = "group_u_FCC.local_gen"

#Mandatory: RDFanalysis class where the use defines the operations on the TTree
class RDFanalysis():

    #__________________________________________________________
    #Mandatory: analysers funtion to define the analysers to process, please make sure you return the last dataframe, in this example it is df2
    def analysers(df):
        df2 = (df
               #############################################
               ##          Aliases for # in python        ##
               #############################################
               .Alias("MCRecoAssociations0", "MCRecoAssociations#0.index")
               .Alias("MCRecoAssociations1", "MCRecoAssociations#1.index")
               .Alias("Particle0", "Particle#0.index")
               .Alias("Particle1", "Particle#1.index")

               #############################################
               ##MC record to study the Z->bb events types##
               #############################################
               .Define("MC_PDG", "FCCAnalyses::Core::MCParticle::get_pdg(Particle)")
               .Define("MC_n",   "int(MC_PDG.size())")
               .Define("MC_M1",  "MCParticle::get_MCMother1(Particle,Particle0)")
               .Define("MC_M2",  "MCParticle::get_MCMother2(Particle,Particle0)")
               .Define("MC_D1",  "MCParticle::get_MCDaughter1(Particle,Particle1)")
               .Define("MC_D2",  "MCParticle::get_MCDaughter2(Particle,Particle1)")
               .Define("MC_x",   "FCCAnalyses::Core::MCParticle::get_vertex_x(Particle)")
               .Define("MC_y",   "FCCAnalyses::Core::MCParticle::get_vertex_y(Particle)")
               .Define("MC_z",   "FCCAnalyses::Core::MCParticle::get_vertex_z(Particle)")
               .Define("MC_e",   "FCCAnalyses::Core::MCParticle::get_e(Particle)")
               .Define("MC_m",   "FCCAnalyses::Core::MCParticle::get_mass(Particle)")

               #############################################
               ##               Build MC Vertex           ##
               #############################################
               .Define("MCVertexObject", "Vertexing::get_MCVertexObject(Particle, Particle0)")
               .Define("MC_Vertex_x",    "Vertexing::get_MCVertex_x(MCVertexObject)")
               .Define("MC_Vertex_y",    "Vertexing::get_MCVertex_y(MCVertexObject)")
               .Define("MC_Vertex_z",    "Vertexing::get_MCVertex_z(MCVertexObject)")
               .Define("MC_Vertex_ind",  "Vertexing::get_MCindMCVertex(MCVertexObject)")
               .Define("MC_Vertex_ntrk", "Vertexing::get_NTracksMCVertex(MCVertexObject)")
               .Define("MC_Vertex_n",    "int(MC_Vertex_x.size())")
               .Define("MC_Vertex_PDG",  "Vertexing::get_MCpdgMCVertex(MCVertexObject, Particle)")
               .Define("MC_Vertex_PDGmother",  "Vertexing::get_MCpdgMotherMCVertex(MCVertexObject, Particle)")
               .Define("MC_Vertex_PDGgmother", "Vertexing::get_MCpdgGMotherMCVertex(MCVertexObject, Particle)")

               #############################################
               ##              Build Reco Vertex          ##
               #############################################
               .Define("VertexObject", "Vertexing::get_VertexObject(MCVertexObject,ReconstructedParticles,EFlowTrack_1,MCRecoAssociations0,MCRecoAssociations1)")

               #############################################
               ##          Build PV var and filter        ##
               #############################################
               .Define("EVT_hasPV",    "Vertexing::hasPV(VertexObject)")
               .Define("EVT_NtracksPV", "float(Vertexing::get_PV_ntracks(VertexObject))")
               .Define("EVT_NVertex",   "float(VertexObject.size())")
               .Filter("EVT_hasPV==1")


               #############################################
               ##          Build RECO P with PID          ##
               #############################################
               .Define("RecoPartPID" ,"ReconstructedParticle2MC::PID(ReconstructedParticles, MCRecoAssociations0,MCRecoAssociations1,Particle)")

               #############################################
               ##    Build RECO P with PID at vertex      ##
               #############################################
               .Define("RecoPartPIDAtVertex" ,"Vertexing::get_RP_atVertex(RecoPartPID, VertexObject)")

               #############################################
               ##         Build vertex variables          ##
               #############################################
               .Define("Vertex_x",        "Vertexing::get_Vertex_x(VertexObject)")
               .Define("Vertex_y",        "Vertexing::get_Vertex_y(VertexObject)")
               .Define("Vertex_z",        "Vertexing::get_Vertex_z(VertexObject)")
               .Define("Vertex_xErr",     "Vertexing::get_Vertex_xErr(VertexObject)")
               .Define("Vertex_yErr",     "Vertexing::get_Vertex_yErr(VertexObject)")
               .Define("Vertex_zErr",     "Vertexing::get_Vertex_zErr(VertexObject)")

               .Define("Vertex_chi2",     "Vertexing::get_Vertex_chi2(VertexObject)")
               .Define("Vertex_mcind",    "Vertexing::get_Vertex_indMC(VertexObject)")
               .Define("Vertex_ind",      "Vertexing::get_Vertex_ind(VertexObject)")
               .Define("Vertex_isPV",     "Vertexing::get_Vertex_isPV(VertexObject)")
               .Define("Vertex_ntrk",     "Vertexing::get_Vertex_ntracks(VertexObject)")
               .Define("Vertex_n",        "int(Vertex_x.size())")
               .Define("Vertex_mass",     "Vertexing::get_Vertex_mass(VertexObject,RecoPartPIDAtVertex)")

               .Define("Vertex_d2PV",     "Vertexing::get_Vertex_d2PV(VertexObject,-1)")
               .Define("Vertex_d2PVx",    "Vertexing::get_Vertex_d2PV(VertexObject,0)")
               .Define("Vertex_d2PVy",    "Vertexing::get_Vertex_d2PV(VertexObject,1)")
               .Define("Vertex_d2PVz",    "Vertexing::get_Vertex_d2PV(VertexObject,2)")

               .Define("Vertex_d2PVErr",  "Vertexing::get_Vertex_d2PVError(VertexObject,-1)")
               .Define("Vertex_d2PVxErr", "Vertexing::get_Vertex_d2PVError(VertexObject,0)")
               .Define("Vertex_d2PVyErr", "Vertexing::get_Vertex_d2PVError(VertexObject,1)")
               .Define("Vertex_d2PVzErr", "Vertexing::get_Vertex_d2PVError(VertexObject,2)")

               .Define("Vertex_d2PVSig",  "Vertex_d2PV/Vertex_d2PVErr")
               .Define("Vertex_d2PVxSig", "Vertex_d2PVx/Vertex_d2PVxErr")
               .Define("Vertex_d2PVySig", "Vertex_d2PVy/Vertex_d2PVyErr")
               .Define("Vertex_d2PVzSig", "Vertex_d2PVz/Vertex_d2PVzErr")

               .Define("Vertex_d2MC",     "Vertexing::get_Vertex_d2MC(VertexObject,MCVertexObject,Vertex_mcind,-1)")
               .Define("Vertex_d2MCx",    "Vertexing::get_Vertex_d2MC(VertexObject,MCVertexObject,Vertex_mcind,0)")
               .Define("Vertex_d2MCy",    "Vertexing::get_Vertex_d2MC(VertexObject,MCVertexObject,Vertex_mcind,1)")
               .Define("Vertex_d2MCz",    "Vertexing::get_Vertex_d2MC(VertexObject,MCVertexObject,Vertex_mcind,2)")

               .Define("EVT_dPV2DVmin",   "Vertexing::get_dPV2DV_min(Vertex_d2PV)")
               .Define("EVT_dPV2DVmax",   "Vertexing::get_dPV2DV_max(Vertex_d2PV)")
               .Define("EVT_dPV2DVave",   "Vertexing::get_dPV2DV_ave(Vertex_d2PV)")

               #############################################
               ##        Build B -> kpie+e- candidates      ##
               #############################################
               .Define("KPiEECandidates",         "HeavyFlavour::build_B2Kstee(VertexObject,RecoPartPIDAtVertex)")

               #############################################
               ##       Filter Tau -> 3Pi candidates      ##
               #############################################
               .Define("EVT_NKPiEE",              "float(HeavyFlavour::getFCCAnalysesComposite_N(KPiEECandidates))")
               #.Filter("EVT_NKPiEE>0")


               #############################################
               ##              Build the thrust           ##
               #############################################
               .Define("RP_e",          "ReconstructedParticle::get_e(RecoPartPIDAtVertex)")
               .Define("RP_px",         "ReconstructedParticle::get_px(RecoPartPIDAtVertex)")
               .Define("RP_py",         "ReconstructedParticle::get_py(RecoPartPIDAtVertex)")
               .Define("RP_pz",         "ReconstructedParticle::get_pz(RecoPartPIDAtVertex)")
               .Define("RP_charge",     "ReconstructedParticle::get_charge(RecoPartPIDAtVertex)")

               .Define("EVT_thrustNP",      'EventShape::minimize_thrust("Minuit2","Migrad")(RP_px, RP_py, RP_pz)')
               .Define("RP_thrustangleNP",  'EventShape::getAxisCosTheta(EVT_thrustNP, RP_px, RP_py, RP_pz)')
               .Define("EVT_thrust",        'EventShape::getThrustPointing(RP_thrustangleNP, RP_e, EVT_thrustNP, 1.)')
               .Define("RP_thrustangle",    'EventShape::getAxisCosTheta(EVT_thrust, RP_px, RP_py, RP_pz)')


               #############################################
               ##        Get thrust related values        ##
               #############################################
               ##hemis0 == negative angle == max energy hemisphere if pointing
               ##hemis1 == positive angle == min energy hemisphere if pointing
               .Define("EVT_thrusthemis0_n",    "EventShape::getAxisN(0)(RP_thrustangle, RP_charge)")
               .Define("EVT_thrusthemis1_n",    "EventShape::getAxisN(1)(RP_thrustangle, RP_charge)")
               .Define("EVT_thrusthemis0_e",    "EventShape::getAxisEnergy(0)(RP_thrustangle, RP_charge, RP_e)")
               .Define("EVT_thrusthemis1_e",    "EventShape::getAxisEnergy(1)(RP_thrustangle, RP_charge, RP_e)")

               .Define("EVT_ThrustEmax_E",         "EVT_thrusthemis0_e.at(0)")
               .Define("EVT_ThrustEmax_Echarged",  "EVT_thrusthemis0_e.at(1)")
               .Define("EVT_ThrustEmax_Eneutral",  "EVT_thrusthemis0_e.at(2)")
               .Define("EVT_ThrustEmax_N",         "float(EVT_thrusthemis0_n.at(0))")
               .Define("EVT_ThrustEmax_Ncharged",  "float(EVT_thrusthemis0_n.at(1))")
               .Define("EVT_ThrustEmax_Nneutral",  "float(EVT_thrusthemis0_n.at(2))")

               .Define("EVT_ThrustEmin_E",         "EVT_thrusthemis1_e.at(0)")
               .Define("EVT_ThrustEmin_Echarged",  "EVT_thrusthemis1_e.at(1)")
               .Define("EVT_ThrustEmin_Eneutral",  "EVT_thrusthemis1_e.at(2)")
               .Define("EVT_ThrustEmin_N",         "float(EVT_thrusthemis1_n.at(0))")
               .Define("EVT_ThrustEmin_Ncharged",  "float(EVT_thrusthemis1_n.at(1))")
               .Define("EVT_ThrustEmin_Nneutral",  "float(EVT_thrusthemis1_n.at(2))")


               .Define("Vertex_thrust_angle",   "Vertexing::get_Vertex_thrusthemis_angle(VertexObject, RecoPartPIDAtVertex, EVT_thrust)")
               .Define("DVertex_thrust_angle",  "Vertexing::get_DVertex_thrusthemis_angle(VertexObject, RecoPartPIDAtVertex, EVT_thrust)")
               ###0 == negative angle==max energy , 1 == positive angle == min energy
               .Define("Vertex_thrusthemis_emin",    "Vertexing::get_Vertex_thrusthemis(Vertex_thrust_angle, 1)")
               .Define("Vertex_thrusthemis_emax",    "Vertexing::get_Vertex_thrusthemis(Vertex_thrust_angle, 0)")

               .Define("EVT_ThrustEmin_NDV", "float(HeavyFlavour::get_Npos(DVertex_thrust_angle))")
               .Define("EVT_ThrustEmax_NDV", "float(HeavyFlavour::get_Nneg(DVertex_thrust_angle))")

               .Define("EVT_Thrust_Mag",  "EVT_thrust.at(0)")
               .Define("EVT_Thrust_X",    "EVT_thrust.at(1)")
               .Define("EVT_Thrust_XErr", "EVT_thrust.at(2)")
               .Define("EVT_Thrust_Y",    "EVT_thrust.at(3)")
               .Define("EVT_Thrust_YErr", "EVT_thrust.at(4)")
               .Define("EVT_Thrust_Z",    "EVT_thrust.at(5)")
               .Define("EVT_Thrust_ZErr", "EVT_thrust.at(6)")


               .Define("DV_tracks", "HeavyFlavour::get_pseudotrack(VertexObject,RecoPartPIDAtVertex)")

               .Define("DV_d0",            "Tracks::get_trackd0(DV_tracks)")
               .Define("DV_z0",            "Tracks::get_trackz0(DV_tracks)")

               .Define("KPiEECandidates_mass",    "HeavyFlavour::getFCCAnalysesComposite_mass(KPiEECandidates)")
               .Define("KPiEECandidates_q",       "HeavyFlavour::getFCCAnalysesComposite_charge(KPiEECandidates)")
               .Define("KPiEECandidates_vertex",  "HeavyFlavour::getFCCAnalysesComposite_vertex(KPiEECandidates)")
               .Define("KPiEECandidates_mcvertex","HeavyFlavour::getFCCAnalysesComposite_mcvertex(KPiEECandidates,VertexObject)")
               .Define("KPiEECandidates_px",      "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates,0)")
               .Define("KPiEECandidates_py",      "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates,1)")
               .Define("KPiEECandidates_pz",      "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates,2)")
               .Define("KPiEECandidates_p",       "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates,-1)")
               .Define("KPiEECandidates_B",       "HeavyFlavour::getFCCAnalysesComposite_B(KPiEECandidates, VertexObject, RecoPartPIDAtVertex)")

               .Define("KPiEECandidates_track",   "HeavyFlavour::getFCCAnalysesComposite_track(KPiEECandidates, VertexObject)")
               .Define("KPiEECandidates_d0",      "Tracks::get_trackd0(KPiEECandidates_track)")
               .Define("KPiEECandidates_z0",      "Tracks::get_trackz0(KPiEECandidates_track)")

               .Define("KPiEECandidates_anglethrust", "HeavyFlavour::getFCCAnalysesComposite_anglethrust(KPiEECandidates, EVT_thrust)")
               .Define("CUT_hasCandEmin",           "HeavyFlavour::has_anglethrust_emin(KPiEECandidates_anglethrust)")
               #.Filter("CUT_hasCandEmin>0")

               .Define("KPiEECandidates_rho",     "HeavyFlavour::build_rho(KPiEECandidates, VertexObject, RecoPartPIDAtVertex)")
               .Define("KPiEECandidates_rho1mass","ReconstructedParticle::get_mass(KPiEECandidates_rho, 0)")
               .Define("KPiEECandidates_rho2mass","ReconstructedParticle::get_mass(KPiEECandidates_rho, 1)")
               .Define("KPiEECandidates_rho1px",  "ReconstructedParticle::get_px(KPiEECandidates_rho, 0)")
               .Define("KPiEECandidates_rho2px",  "ReconstructedParticle::get_px(KPiEECandidates_rho, 1)")

               .Define("KPiEECandidates_rho1py",  "ReconstructedParticle::get_py(KPiEECandidates_rho, 0)")
               .Define("KPiEECandidates_rho2py",  "ReconstructedParticle::get_py(KPiEECandidates_rho, 1)")

               .Define("KPiEECandidates_rho1pz",  "ReconstructedParticle::get_pz(KPiEECandidates_rho, 0)")
               .Define("KPiEECandidates_rho2pz",  "ReconstructedParticle::get_pz(KPiEECandidates_rho, 1)")

               .Define("KPiEECandidates_pion1px", "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 0, 0)")
               .Define("KPiEECandidates_pion1py", "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 0, 1)")
               .Define("KPiEECandidates_pion1pz", "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 0, 2)")
               .Define("KPiEECandidates_pion1p",  "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 0, -1)")
               .Define("KPiEECandidates_pion1q",  "HeavyFlavour::getFCCAnalysesComposite_q(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 0)")
               .Define("KPiEECandidates_pion1d0", "HeavyFlavour::getFCCAnalysesComposite_d0(KPiEECandidates, VertexObject, 0)")
               .Define("KPiEECandidates_pion1z0", "HeavyFlavour::getFCCAnalysesComposite_z0(KPiEECandidates, VertexObject, 0)")

               .Define("KPiEECandidates_pion2px", "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 1, 0)")
               .Define("KPiEECandidates_pion2py", "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 1, 1)")
               .Define("KPiEECandidates_pion2pz", "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 1, 2)")
               .Define("KPiEECandidates_pion2p",  "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 1, -1)")
               .Define("KPiEECandidates_pion2q",  "HeavyFlavour::getFCCAnalysesComposite_q(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 1)")
               .Define("KPiEECandidates_pion2d0", "HeavyFlavour::getFCCAnalysesComposite_d0(KPiEECandidates, VertexObject, 1)")
               .Define("KPiEECandidates_pion2z0", "HeavyFlavour::getFCCAnalysesComposite_z0(KPiEECandidates, VertexObject, 1)")

               .Define("KPiEECandidates_pion3px", "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 2, 0)")
               .Define("KPiEECandidates_pion3py", "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 2, 1)")
               .Define("KPiEECandidates_pion3pz", "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 2, 2)")
               .Define("KPiEECandidates_pion3p",  "HeavyFlavour::getFCCAnalysesComposite_p(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 2, -1)")
               .Define("KPiEECandidates_pion3q",  "HeavyFlavour::getFCCAnalysesComposite_q(KPiEECandidates, VertexObject, RecoPartPIDAtVertex, 2)")
               .Define("KPiEECandidates_pion3d0", "HeavyFlavour::getFCCAnalysesComposite_d0(KPiEECandidates, VertexObject, 2)")
               .Define("KPiEECandidates_pion3z0", "HeavyFlavour::getFCCAnalysesComposite_z0(KPiEECandidates, VertexObject, 2)")


               .Define("TrueKPiEEBc_vertex",        "HeavyFlavour::get_trueVertex(MCVertexObject,Particle,Particle0, 15, 541)")
               .Define("TrueKPiEEBc_track",         "HeavyFlavour::get_truetrack(TrueKPiEEBc_vertex, MCVertexObject, Particle)")
               .Define("TrueKPiEEBc_d0",            "Tracks::get_trackd0(TrueKPiEEBc_track)")
               .Define("TrueKPiEEBc_z0",            "Tracks::get_trackz0(TrueKPiEEBc_track)")

               .Define("TrueKPiEEBu_vertex",        "HeavyFlavour::get_trueVertex(MCVertexObject,Particle,Particle0, 15, 521)")
           )
        return df2

    #__________________________________________________________
    #Mandatory: output function, please make sure you return the branchlist as a python list
    def output():
        branchList = [

                "MC_PDG","MC_M1","MC_M2","MC_n","MC_D1","MC_D2",
                "MC_x","MC_y","MC_z","MC_e","MC_m",
                "EVT_ThrustEmin_E",          "EVT_ThrustEmax_E",
                "EVT_ThrustEmin_Echarged",   "EVT_ThrustEmax_Echarged",
                "EVT_ThrustEmin_Eneutral",   "EVT_ThrustEmax_Eneutral",
                "EVT_ThrustEmin_N",          "EVT_ThrustEmax_N",
                "EVT_ThrustEmin_Ncharged",   "EVT_ThrustEmax_Ncharged",
                "EVT_ThrustEmin_Nneutral",   "EVT_ThrustEmax_Nneutral",
                "EVT_ThrustEmin_NDV",        "EVT_ThrustEmax_NDV",
                "EVT_Thrust_Mag",
                "EVT_Thrust_X",  "EVT_Thrust_XErr",
                "EVT_Thrust_Y",  "EVT_Thrust_YErr",
                "EVT_Thrust_Z",  "EVT_Thrust_ZErr",

                "EVT_NtracksPV", "EVT_NVertex", "EVT_NKPiEE",

                "EVT_dPV2DVmin","EVT_dPV2DVmax","EVT_dPV2DVave",

                "MC_Vertex_x", "MC_Vertex_y", "MC_Vertex_z",
                "MC_Vertex_ntrk", "MC_Vertex_n",

                "MC_Vertex_PDG","MC_Vertex_PDGmother","MC_Vertex_PDGgmother",

                "Vertex_x", "Vertex_y", "Vertex_z",
                "Vertex_xErr", "Vertex_yErr", "Vertex_zErr",
                "Vertex_isPV", "Vertex_ntrk", "Vertex_chi2", "Vertex_n",
                "Vertex_thrust_angle", "Vertex_thrusthemis_emin", "Vertex_thrusthemis_emax",

                "Vertex_d2PV", "Vertex_d2PVx", "Vertex_d2PVy", "Vertex_d2PVz",
                "Vertex_d2PVErr", "Vertex_d2PVxErr", "Vertex_d2PVyErr", "Vertex_d2PVzErr",
                "Vertex_mass",
                "DV_d0","DV_z0",

                "TrueKPiEEBc_vertex","TrueKPiEEBc_d0","TrueKPiEEBc_z0",
                "TrueKPiEEBu_vertex",

                "KPiEECandidates_mass", "KPiEECandidates_vertex", "KPiEECandidates_mcvertex", "KPiEECandidates_B",
                "KPiEECandidates_px", "KPiEECandidates_py", "KPiEECandidates_pz", "KPiEECandidates_p", "KPiEECandidates_q",
                "KPiEECandidates_d0",  "KPiEECandidates_z0","KPiEECandidates_anglethrust",

                "KPiEECandidates_rho1px", "KPiEECandidates_rho1py", "KPiEECandidates_rho1pz","KPiEECandidates_rho1mass",
                "KPiEECandidates_rho2px", "KPiEECandidates_rho2py", "KPiEECandidates_rho2pz","KPiEECandidates_rho2mass",

                "KPiEECandidates_pion1px", "KPiEECandidates_pion1py", "KPiEECandidates_pion1pz",
                "KPiEECandidates_pion1p", "KPiEECandidates_pion1q", "KPiEECandidates_pion1d0", "KPiEECandidates_pion1z0",
                "KPiEECandidates_pion2px", "KPiEECandidates_pion2py", "KPiEECandidates_pion2pz",
                "KPiEECandidates_pion2p", "KPiEECandidates_pion2q", "KPiEECandidates_pion2d0", "KPiEECandidates_pion2z0",
                "KPiEECandidates_pion3px", "KPiEECandidates_pion3py", "KPiEECandidates_pion3pz",
                "KPiEECandidates_pion3p", "KPiEECandidates_pion3q", "KPiEECandidates_pion3d0", "KPiEECandidates_pion3z0",

                ]
        return branchList
