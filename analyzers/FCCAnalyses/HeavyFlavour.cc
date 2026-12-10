#include "FCCAnalyses/HeavyFlavour.h"
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <vector>
// EDM4hep
#include "edm4hep/EDM4hepVersion.h"
#if __has_include("edm4hep/utils/bit_utils.h")
#include "edm4hep/utils/bit_utils.h"
#endif
// FCCAnalyses
#include "FCCAnalyses/Core/MCParticle.h"
#include "FCCAnalyses/Core/ReconstructedParticle.h"
#include "FCCAnalyses/Core/ReconstructedParticle2MC.h"
#include "FCCAnalyses/Tracks.h"
#include "FCCAnalyses/Vertexing.h"
#include "FCCAnalyses/Vertexing/FitterSimple.h"

namespace FCCAnalyses::HeavyFlavour {

namespace {
bool isPrimaryVtx(const edm4hep::VertexData& vertex) {
#if EDM4HEP_BUILD_VERSION <= EDM4HEP_VERSION(0, 10, 5)
  return vertex.primary == 1;
#else
  return edm4hep::utils::checkBit(vertex.type,
                                  edm4hep::Vertex::BITPrimaryVertex);
#endif
}
} // namespace

int get_Npos(ROOT::VecOps::RVec<float> in){
  int result=0;
  for(auto &p:in)
    if (p>0.)result+=1;
  return result;
}
int get_Nneg(ROOT::VecOps::RVec<float> in){
  int result=0;
  for(auto &p:in)
    if (p<0.)result+=1;
  return result;
}

ROOT::VecOps::RVec<int> get_trueVertex(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex,
						ROOT::VecOps::RVec<edm4hep::MCParticleData> mc,
						ROOT::VecOps::RVec<int> ind,
						int mother,
						int grandmother){

  //std::cout<<"NEW EVENT"<<std::endl;
  ROOT::VecOps::RVec<int> result;
  for (size_t i = 0; i < vertex.size(); ++i) {
    ROOT::VecOps::RVec<int> mother_ind = vertex.at(i).mother_ind;
    for (size_t j = 0; j < mother_ind.size(); ++j) {
      if (fabs(mc.at(mother_ind.at(j)).PDG)==mother){
	for (size_t k = mc.at(mother_ind.at(j)).parents_begin; k < mc.at(mother_ind.at(j)).parents_end; ++k){
	  if (fabs(mc.at(ind.at(k)).PDG)==grandmother) {
	    result.push_back(i);
	    //std::cout <<"i ="<< i << "  j=" << j << "  k=" << k << "  mother PDG " << mc.at(mother_ind.at(j)).PDG
	    //	      << "  gmother PDG " << mc.at(ind.at(k)).PDG<< std::endl;

	  }
	}

      }
    }
    //result.push_back(i);

  }
  return result;
}

ROOT::VecOps::RVec<FCCAnalysesComposite2>
add_truthmatched2(ROOT::VecOps::RVec<FCCAnalysesComposite2> comp,
                  ROOT::VecOps::RVec<edm4hep::MCParticleData> mc,
                  ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
                  ROOT::VecOps::RVec<int> rp2mc,
                  ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData>,
                  ROOT::VecOps::RVec<int> ind) {

  for (size_t i = 0; i < comp.size(); ++i) {
    ROOT::VecOps::RVec<int> index = vertex.at(comp.at(i).vertex).reco_ind;
    ROOT::VecOps::RVec<int> mother;
    ROOT::VecOps::RVec<int> motherPDG;

    for (size_t j = 0; j < index.size(); ++j) {

      int mcassoc = rp2mc.at(index.at(j));
      int mother1 = Core::MCParticle::getMC_parent(0, mc.at(mcassoc), ind);
      mother.push_back(mother1);
      motherPDG.push_back(mc.at(mother1).PDG);
    }

    if (mother.size()>0){
      bool truthmatched=true;
      int tmpmother = mother.at(0);
      int tmpmotherpdg = motherPDG.at(0);
      for (size_t k = 1; k < mother.size(); ++k) {
	if (tmpmother!=mother.at(k) || tmpmotherpdg!=motherPDG.at(k))truthmatched=false;
      }

      if (truthmatched==true) comp.at(i).mc_index=mother.at(0);
      else comp.at(i).mc_index=-999;

    }
  }
  return comp;
}

int getFCCAnalysesComposite_N(ROOT::VecOps::RVec<FCCAnalysesComposite2> in){
  return in.size();
}

ROOT::VecOps::RVec<float> getFCCAnalysesComposite_mass(ROOT::VecOps::RVec<FCCAnalysesComposite2> in){
  ROOT::VecOps::RVec<float> result;
  for (auto & p: in) {
    result.push_back(p.particle.M());
  }
  return result;
}

ROOT::VecOps::RVec<float> getFCCAnalysesComposite_mass(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
								ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  ROOT::VecOps::RVec<float> result;
  for (auto & p: in) {
    ROOT::VecOps::RVec< TVector3 >  updated_track_momentum_at_vertex = vertex.at(p.vertex).updated_track_momentum_at_vertex;
    TLorentzVector tlv;
    for (size_t i = 0; i < updated_track_momentum_at_vertex.size(); ++i) {
      TLorentzVector tlvtmp;
      tlvtmp.SetXYZM( updated_track_momentum_at_vertex.at(i).Px(),
		      updated_track_momentum_at_vertex.at(i).Py(),
		      updated_track_momentum_at_vertex.at(i).Pz(),
		      p.particle.M());
      tlv+=tlvtmp;

    }
    result.push_back(tlv.M());
  }
  return result;
}

ROOT::VecOps::RVec<float> getFCCAnalysesComposite_mass(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
							   ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							   ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
							   int index){

  ROOT::VecOps::RVec<float> result;
  for (auto & p: in) {

    int recoind = vertex.at(p.vertex).reco_ind.at(index);
    result.push_back(recop.at(recoind).mass);
  }
  return result;
}

ROOT::VecOps::RVec<int> getFCCAnalysesComposite_type(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
							   ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							   ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
							   int index){

  ROOT::VecOps::RVec<int> result;
  for (auto & p: in) {

    int recoind = vertex.at(p.vertex).reco_ind.at(index);
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
    result.push_back(recop.at(recoind).PDG);
#else
    result.push_back(recop.at(recoind).type);
#endif
  }
  return result;
}

ROOT::VecOps::RVec<int> getFCCAnalysesComposite_vertex(ROOT::VecOps::RVec<FCCAnalysesComposite2> in){
  ROOT::VecOps::RVec<int> result;
  for (auto & p: in) {
    result.push_back(p.vertex);
  }
  return result;
}

ROOT::VecOps::RVec<int> getFCCAnalysesComposite_mcvertex(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
								  ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  ROOT::VecOps::RVec<int> result;
  for (auto & p: in) {
    result.push_back(vertex.at(p.vertex).mc_ind);
  }
  return result;
}

ROOT::VecOps::RVec<float> getFCCAnalysesComposite_B(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
							     ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							     ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop){

  ROOT::VecOps::RVec<float> result;
  for (auto & p: in) {
    float energy=0;
    ROOT::VecOps::RVec<int> reco_ind = vertex.at(p.vertex).reco_ind;
    std::vector<int> reco_indstd;
    for (size_t i = 0; i < reco_ind.size(); ++i) reco_indstd.push_back(reco_ind.at(i));

    for (size_t i = 0; i < recop.size(); ++i) {
      std::vector<int>::iterator it = std::find(reco_indstd.begin(), reco_indstd.end(), i);
      if (it!=reco_indstd.end()) continue;
      energy+=recop.at(i).energy;
    }
    result.push_back(energy);
  }
  return result;

}

ROOT::VecOps::RVec<float> getFCCAnalysesComposite_p(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
							     int i){
  ROOT::VecOps::RVec<float> result;
  for (auto & p: in) {
    if (i==0)result.push_back(p.particle.Px());
    else if (i==1)result.push_back(p.particle.Py());
    else if (i==2)result.push_back(p.particle.Pz());
    else result.push_back(sqrt(pow(p.particle.Px(),2)+
			       pow(p.particle.Py(),2)+
			       pow(p.particle.Pz(),2)));
  }
  return result;
}

ROOT::VecOps::RVec<float> getFCCAnalysesComposite_p(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
							     ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							     ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
							     int index,
							     int type){

  ROOT::VecOps::RVec<float> result;
  for (auto & p: in) {

    int recoind = vertex.at(p.vertex).reco_ind.at(index);

    if (type==0)result.push_back(recop.at(recoind).momentum.x);
    else if (type==1)result.push_back(recop.at(recoind).momentum.y);
    else if (type==2)result.push_back(recop.at(recoind).momentum.z);
    else result.push_back(sqrt(pow(recop.at(recoind).momentum.x,2)+
			       pow(recop.at(recoind).momentum.y,2)+
			       pow(recop.at(recoind).momentum.z,2)));
  }
  return result;
}

ROOT::VecOps::RVec<int> getFCCAnalysesComposite_q(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
							   ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							   ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop,
							   int index){

  ROOT::VecOps::RVec<int> result;
  for (auto & p: in) {

    int recoind = vertex.at(p.vertex).reco_ind.at(index);
    result.push_back(recop.at(recoind).charge);
  }
  return result;
}

ROOT::VecOps::RVec<edm4hep::TrackState> get_truetrack(ROOT::VecOps::RVec<int> in,
							       ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex,
							       ROOT::VecOps::RVec<edm4hep::MCParticleData> mc){

  ROOT::VecOps::RVec<edm4hep::TrackState> result;
  float charge=0;
  float norm = 1e-3;   // to convert from mm to meters
  for (auto & p: in){

    ROOT::VecOps::RVec<int> mc_ind = vertex.at(p).mc_ind;
    TLorentzVector tlv;
    for (size_t i = 0; i < mc_ind.size(); ++i){
      TLorentzVector tlvtmp;
      tlvtmp.SetXYZM(mc.at(mc_ind.at(i)).momentum.x,
		     mc.at(mc_ind.at(i)).momentum.y,
		     mc.at(mc_ind.at(i)).momentum.z,
		     mc.at(mc_ind.at(i)).mass);
      tlv+=tlvtmp;
      charge+=mc.at(mc_ind.at(i)).charge;
    }

    edm4hep::TrackState track;
    TVector3 vertexFB( vertex.at(p).vertex.X() * norm,
		       vertex.at(p).vertex.Y() * norm,
		       vertex.at(p).vertex.Z() * norm);

    TVector3 momentum ( tlv.Px(),tlv.Py(),tlv.Pz());

    TVectorD track_param = Vertexing::XPtoPar( vertexFB, momentum, charge );

    track.D0        = track_param[0] * 1e3 ; // from meters to mm
    track.phi       = track_param[1];
    track.omega     = track_param[2] / ( 0.5*1e3 ) ; // C from Franco = rho/2, and convert from m-1 to mm-1

    // need to change here, because the TracSTate of edm4heo currently use
    // the wrong sign !
    track.omega = -track.omega ;

    track.Z0        = track_param[3] * 1e3  ;   // from meters to mm
    track.tanLambda = track_param[4];

    track.referencePoint.x = vertexFB[0];
    track.referencePoint.y = vertexFB[1];
    track.referencePoint.z = vertexFB[2];
    result.push_back(track);

  }
  return result;
}

ROOT::VecOps::RVec<edm4hep::TrackState> get_pseudotrack(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
								 ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop){
  ROOT::VecOps::RVec<edm4hep::TrackState> result;
  float norm = 1e-3;   // to convert from mm to meters
  for (auto & p: vertex){
    if (isPrimaryVtx(p.vertex))continue;
    edm4hep::TrackState track;
    TVector3 vertexFB( p.vertex.position.x * norm,
		       p.vertex.position.y * norm,
		       p.vertex.position.z * norm);
    TLorentzVector pseudop;
    float pseudopq=0.;
    for (auto &q:p.reco_ind){
      TLorentzVector pseudotmp;
      pseudotmp.SetXYZM(recop.at(q).momentum.x,
			recop.at(q).momentum.y,
			recop.at(q).momentum.z,
			recop.at(q).mass);
      pseudop+=pseudotmp;
      pseudopq+=recop.at(q).charge;
    }

    //std::cout<<"px, py, pz= " << pseudop.Px() << "  "<< pseudop.Py()<<"  "<<pseudop.Pz()<<std::endl;
    //std::cout<<"x, y, z=    " << vertexFB.X() << "  "<< vertexFB.Y()<<"  "<<vertexFB.Z()<<std::endl;
    //std::cout <<"charge="<<pseudopq<<std::endl;

    TVector3 momentum ( pseudop.Px(),pseudop.Py(),pseudop.Pz());

    TVectorD track_param = Vertexing::XPtoPar( vertexFB, momentum, pseudopq );

    track.D0        = track_param[0] * 1e3 ; // from meters to mm
    track.phi       = track_param[1];
    track.omega     = track_param[2] / ( 0.5*1e3 ) ; // C from Franco = rho/2, and convert from m-1 to mm-1

    // need to change here, because the TracSTate of edm4heo currently use
    // the wrong sign !
    track.omega = -track.omega ;

    track.Z0        = track_param[3] * 1e3  ;   // from meters to mm
    track.tanLambda = track_param[4];

    track.referencePoint.x = vertexFB[0];
    track.referencePoint.y = vertexFB[1];
    track.referencePoint.z = vertexFB[2];

    //    std::cout <<"mag field D0, Z0    =  "<<track.D0<<"  "<<track.Z0<<std::endl;
    // std::cout <<"NO mag field D0, Z0 =  "<<Tracks::get_d0(vertexFB, momentum)*1e3<<"  "<<Tracks::get_z0(vertexFB, momentum)*1e3<<std::endl;

    track.D0        =  Tracks::get_d0(vertexFB, momentum)*1e3; // from meters to mm
    track.Z0        =  Tracks::get_z0(vertexFB, momentum)*1e3 ;   // from meters to mm

    result.push_back(track);
  }
  return result;
}

ROOT::VecOps::RVec<edm4hep::TrackState> getFCCAnalysesComposite_track(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
									       ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex){
  ROOT::VecOps::RVec<edm4hep::TrackState> result;
  float norm = 1e-3;   // to convert from mm to meters
  for (auto & p: in){

    edm4hep::TrackState track;
    TVector3 vertexFB( vertex.at(p.vertex).vertex.position.x * norm,
		       vertex.at(p.vertex).vertex.position.y * norm,
		       vertex.at(p.vertex).vertex.position.z * norm);
    TVector3 momentum ( p.particle.Px(),p.particle.Py(),p.particle.Pz());

    TVectorD track_param = Vertexing::XPtoPar( vertexFB, momentum, p.charge );

    track.D0        = track_param[0] * 1e3 ; // from meters to mm
    track.phi       = track_param[1];
    track.omega     = track_param[2] / ( 0.5*1e3 ) ; // C from Franco = rho/2, and convert from m-1 to mm-1

    // need to change here, because the TracSTate of edm4heo currently use
    // the wrong sign !
    track.omega = -track.omega ;

    track.Z0        = track_param[3] * 1e3  ;   // from meters to mm
    track.tanLambda = track_param[4];

    track.referencePoint.x = vertexFB[0];
    track.referencePoint.y = vertexFB[1];
    track.referencePoint.z = vertexFB[2];

    track.D0        =  Tracks::get_d0(vertexFB, momentum)*1e3; // from meters to mm
    track.Z0        =  Tracks::get_z0(vertexFB, momentum)*1e3 ;   // from meters to mm

    result.push_back(track);
  }
  return result;
}

ROOT::VecOps::RVec<float> getFCCAnalysesComposite_d0(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
							      ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							      int index){
  ROOT::VecOps::RVec<float> result;
  for (auto & p: in) {
    float d0 = vertex.at(p.vertex).updated_track_parameters.at(index)[0];
    result.push_back(d0);
  }
  return result;
}

ROOT::VecOps::RVec<float> getFCCAnalysesComposite_z0(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
							      ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
							      int index){
  ROOT::VecOps::RVec<float> result;
  for (auto & p: in) {
    float z0 = vertex.at(p.vertex).updated_track_parameters.at(index)[3];
    result.push_back(z0);
  }
  return result;
}

ROOT::VecOps::RVec<int> getFCCAnalysesComposite_charge(ROOT::VecOps::RVec<FCCAnalysesComposite2> in){
  ROOT::VecOps::RVec<int> result;
  for (auto & p: in) {
    result.push_back(p.charge);
  }
  return result;
}

ROOT::VecOps::RVec<int> getFCCAnalysesComposite_truthMatch(ROOT::VecOps::RVec<FCCAnalysesComposite2> in){
  ROOT::VecOps::RVec<int> result;
  for (auto & p: in) {
    result.push_back(p.mc_index);
  }
  return result;
}

ROOT::VecOps::RVec<FCCAnalysesComposite2> build_tau23pi(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
								 ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop){

  ROOT::VecOps::RVec<FCCAnalysesComposite2> result;

  int counter=0;
  for (auto &p:vertex){
    //not consider PV
    if (isPrimaryVtx(p.vertex)){counter+=1;continue;}
    //exactly 3 tracks
    if (p.ntracks!=3){counter+=1;continue;}

    //3 tracks id as pions, |charge| is 1
    bool is3pi=true;
    int charge=0;
    for (auto &r:p.reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG != 211)is3pi=false;
#else
      if (recop.at(r).type != 211)is3pi=false;
#endif
      charge+=recop.at(r).charge;
    }
    if (is3pi==false){counter+=1; continue;}
    if (fabs(charge)!=1){counter+=1; continue;}

    FCCAnalysesComposite2 comp;
    comp.vertex = counter;
    comp.particle = Core::ReconstructedParticle::build_tlv(recop,p.reco_ind);
    comp.charge = charge;

    result.push_back(comp);
    counter+=1;
  }
  return result;
}

ROOT::VecOps::RVec<FCCAnalysesComposite2> build_B2Kstee(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
								 ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop){

  ROOT::VecOps::RVec<FCCAnalysesComposite2> result;

  int counter=0;
  for (auto &p:vertex){
    //not consider PV
    if (isPrimaryVtx(p.vertex)){counter+=1;continue;}
    //exactly 4 tracks
    if (p.ntracks!=4){counter+=1;continue;}

    //2 tracks id as e+ e-
    int charge_ee=0;
    int nobj_ee=0;
    for (auto &r:p.reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG==11){
#else
      if (recop.at(r).type==11){
#endif
	nobj_ee+=1;
	charge_ee+=recop.at(r).charge;
      }
    }
     //1 tracks id as kaon
    int charge_k=0;
    int nobj_k=0;
    for (auto &r:p.reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG==321 ){
#else
      if (recop.at(r).type==321 ){
#endif
	nobj_k+=1;
	charge_k+=recop.at(r).charge;
      }
    }

   //1 tracks id as pion
    int charge_pi=0;
    int nobj_pi=0;
    for (auto &r:p.reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG==211){
#else
      if (recop.at(r).type==211){
#endif
	nobj_pi+=1;
	charge_pi+=recop.at(r).charge;
      }
    }

    if (nobj_ee!=2){counter+=1; continue;}
    if (nobj_pi!=1){counter+=1; continue;}
    if (nobj_k!=1){counter+=1; continue;}

    if (charge_ee!=0){counter+=1; continue;}
    if (charge_pi+charge_k!=0){counter+=1; continue;}
    FCCAnalysesComposite2 comp;
    comp.vertex = counter;
    comp.particle = Core::ReconstructedParticle::build_tlv(recop,p.reco_ind);
    comp.charge = charge_ee+charge_pi+charge_k;

    result.push_back(comp);
    counter+=1;
  }
  return result;
}

ROOT::VecOps::RVec<FCCAnalysesComposite2> build_B2Kstmumu(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
								   ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop){

  ROOT::VecOps::RVec<FCCAnalysesComposite2> result;

  int counter=0;
  for (auto &p:vertex){
    //not consider PV
    if (isPrimaryVtx(p.vertex)){counter+=1;continue;}
    //exactly 4 tracks
    if (p.ntracks!=4){counter+=1;continue;}

    //2 tracks id as mu+ mu-
    int charge_mumu=0;
    int nobj_mumu=0;
    for (auto &r:p.reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG==13){
#else
      if (recop.at(r).type==13){
#endif
	nobj_mumu+=1;
	charge_mumu+=recop.at(r).charge;
      }
    }

    //1 tracks id as kaon
    int charge_k=0;
    int nobj_k=0;
    for (auto &r:p.reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG==321 ){
#else
      if (recop.at(r).type==321 ){
#endif
	nobj_k+=1;
	charge_k+=recop.at(r).charge;
      }
    }

   //1 tracks id as pion
    int charge_pi=0;
    int nobj_pi=0;
    for (auto &r:p.reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG==211){
#else
      if (recop.at(r).type==211){
#endif
	nobj_pi+=1;
	charge_pi+=recop.at(r).charge;
      }
    }

    if (nobj_mumu!=2){counter+=1; continue;}
    if (nobj_pi!=1){counter+=1; continue;}
    if (nobj_k!=1){counter+=1; continue;}

    if (charge_mumu!=0){counter+=1; continue;}
    if (charge_pi+charge_k!=0){counter+=1; continue;}

    FCCAnalysesComposite2 comp;
    comp.vertex = counter;
    comp.particle = Core::ReconstructedParticle::build_tlv(recop,p.reco_ind);
    comp.charge = charge_mumu+charge_pi+charge_k;

    result.push_back(comp);
    counter+=1;
  }
  return result;
}

ROOT::VecOps::RVec<FCCAnalysesComposite2> build_Bd2KstNuNu(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
								    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop){

  ROOT::VecOps::RVec<FCCAnalysesComposite2> result;
  int counter=0;
  for (auto &p:vertex){
    //not consider PV
    if (isPrimaryVtx(p.vertex)){counter+=1;continue;}
    //exactly 2 tracks
    if (p.ntracks!=2){counter+=1;continue;}

    //1 tracks id as kaon
    int charge_k=0;
    int nobj_k=0;
    for (auto &r:p.reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG==321 ){
#else
      if (recop.at(r).type==321 ){
#endif
	nobj_k+=1;
	charge_k+=recop.at(r).charge;
      }
    }

   //1 tracks id as pion
    int charge_pi=0;
    int nobj_pi=0;
    for (auto &r:p.reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG==211){
#else
      if (recop.at(r).type==321 ){
#endif
	nobj_pi+=1;
	charge_pi+=recop.at(r).charge;
      }
    }
    if (nobj_pi!=1){counter+=1; continue;}
    if (nobj_k!=1){counter+=1; continue;}
    if (charge_pi+charge_k!=0){counter+=1; continue;}

    FCCAnalysesComposite2 comp;
    comp.vertex = counter;
    comp.particle = Core::ReconstructedParticle::build_tlv(recop,p.reco_ind);
    comp.charge = charge_pi+charge_k;

    result.push_back(comp);
    counter+=1;
  }
  return result;
}

ROOT::VecOps::RVec<FCCAnalysesComposite2> build_Bs2PhiNuNu(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
								    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop){

  ROOT::VecOps::RVec<FCCAnalysesComposite2> result;
  //loop over the reconstructed vertex collection
  for (size_t i=0;i<vertex.size();i++){

    //not consider PV, exactly 2 tracks
    if (isPrimaryVtx(vertex.at(i).vertex))continue;
    if (vertex.at(i).ntracks!=2)       continue;

    //2 tracks id as kaons
    int charge_phi=0;
    int nobj_phi=0;
    for (auto &r:vertex.at(i).reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG==321 ){
#else
      if (recop.at(r).type==321 ){
#endif
	nobj_phi+=1;
	charge_phi+=recop.at(r).charge;
      }
    }
    //select candidates with exactly 2 kaons and charge 0
    if (nobj_phi!=2)   continue;
    if (charge_phi!=0) continue;

    //build a composite vertex
    FCCAnalysesComposite2 comp;
    comp.vertex = i;
    comp.particle = Core::ReconstructedParticle::build_tlv(recop,vertex.at(i).reco_ind);
    comp.charge = charge_phi;

    //add the composite vertex to the collection
    result.push_back(comp);
  }
  return result;
}

ROOT::VecOps::RVec<FCCAnalysesComposite2> build_Bd2MuMu(ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
								 ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop){

  ROOT::VecOps::RVec<FCCAnalysesComposite2> result;
  //loop over the reconstructed vertex collection
  for (size_t i=0;i<vertex.size();i++){

    //not consider PV, exactly 2 tracks
    if (isPrimaryVtx(vertex.at(i).vertex))continue;
    if (vertex.at(i).ntracks!=2)       continue;

    //2 tracks id as muons
    int charge_Bd=0;
    int nobj_Bd=0;
    for (auto &r:vertex.at(i).reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG==13 ){
#else
      if (recop.at(r).type==13 ){
#endif
	nobj_Bd+=1;
	charge_Bd+=recop.at(r).charge;
      }
    }
    //select candidates with exactly 2 muons and charge 0
    if (nobj_Bd!=2)   continue;
    if (charge_Bd!=0) continue;

    //build a composite vertex
    FCCAnalysesComposite2 comp;
    comp.vertex   = i;
    comp.particle = Core::ReconstructedParticle::build_tlv(recop,vertex.at(i).reco_ind);
    comp.charge   = charge_Bd;

    //add the composite vertex to the collection
    result.push_back(comp);
  }
  return result;
}

sel_tau23pi::sel_tau23pi(float arg_masslow, float arg_masshigh, float arg_p,
                         float arg_angle, bool arg_rho)
    : m_masslow(arg_masslow), m_masshigh(arg_masshigh), m_p(arg_p),
      m_angle(arg_angle), m_rho(arg_rho) {};
ROOT::VecOps::RVec<FCCAnalysesComposite2> sel_tau23pi::operator()(
    ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop) {

  ROOT::VecOps::RVec<FCCAnalysesComposite2> result;
  //std::cout <<"n reco V " << vertex.size()<<std::endl;
  int counter=0;
  for (auto &p:vertex){
    //exactly 3 tracks
    if (p.ntracks!=3){counter+=1;continue;}

    //3 tracks id as pions, |charge| is 1, p cut
    bool is3pi=true;
    bool pcut=true;
    bool hasrho=true;
    int charge=0;
    float angle = -9999999.;
    for (auto &r:p.reco_ind){
#if edm4hep_VERSION > EDM4HEP_VERSION(0, 10, 5)
      if (recop.at(r).PDG!=211)is3pi=false;
#else
      if (recop.at(r).type!=211)is3pi=false;
#endif
      if (Core::ReconstructedParticle::get_p(recop.at(r))<m_p) pcut=false;
      charge+=recop.at(r).charge;
      TVector3 p1( recop.at(r).momentum.x, recop.at(r).momentum.y, recop.at(r).momentum.z );

      for (auto &r2:p.reco_ind){
	if (r==r2)continue;
	TVector3 p2( recop.at(r2).momentum.x, recop.at(r2).momentum.y, recop.at(r2).momentum.z );
	float delta = fabs( p1.Angle( p2 ) );
	if (delta>angle)angle=delta;
	if (recop.at(r).charge!=recop.at(r2).charge){
	  ROOT::VecOps::RVec<int> tmpvec_rho;
	  tmpvec_rho.push_back(r);
	  tmpvec_rho.push_back(r2);
	  float mass_rho=Core::ReconstructedParticle::build_invmass(recop,tmpvec_rho);
	  if (mass_rho>0.9)hasrho=false;
	  if (mass_rho<0.6)hasrho=false;
	}
      }
    }
    if (is3pi==false){counter+=1; continue;}
    if (pcut==false){counter+=1; continue;}
    if (fabs(charge)!=1){counter+=1; continue;}
    if (m_rho && hasrho==false){counter+=1;continue;}
    if (angle>m_angle)continue;

    float mass=Core::ReconstructedParticle::build_invmass(recop,p.reco_ind);
    if (mass>m_masshigh || mass<m_masslow)continue;

    //std::cout << "SELECTED----------------"<<std::endl;
    //std::cout << "charge " << charge << std::endl;
    //std::cout << "mass   " << mass << std::endl;
    //std::cout << "chi2   " << p.vertex.chi2 << std::endl;
    //std::cout << "ntrk   " << p.ntracks << std::endl;
    //std::cout << "recoin   " << p.reco_ind.size() << std::endl;

    FCCAnalysesComposite2 comp;
    comp.vertex = counter;
    comp.particle = Core::ReconstructedParticle::build_tlv(recop,p.reco_ind);
    comp.charge = charge;

    result.push_back(comp);
    counter+=1;
  }
  return result;
}

ROOT::VecOps::RVec<edm4hep::MCParticleData> build_truerho(ROOT::VecOps::RVec<int> vertexind,
								   ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertexMC> vertex,
								   ROOT::VecOps::RVec<edm4hep::MCParticleData> mc){

  ROOT::VecOps::RVec<edm4hep::MCParticleData> result;
  int index= vertexind.at(0);
  Vertexing::FCCAnalysesVertexMC mcver=vertex.at(index);
  ROOT::VecOps::RVec<int> mc_ind = mcver.mc_ind;

  //std::cout <<"new MC cand"<<std::endl;
  //for (size_t i=0; i<mc_ind.size();++i)std::cout <<"MC i="<<i<< " px="<<mc.at(mc_ind.at(i)).momentum.x<< " py="<<mc.at(mc_ind.at(i)).momentum.y<< " pz="<<mc.at(mc_ind.at(i)).momentum.z<<std::endl;

  if (mc.at(mc_ind.at(0)).charge!=mc.at(mc_ind.at(1)).charge){
      edm4hep::MCParticleData cand;
      TLorentzVector rho1;
      rho1.SetXYZM(mc.at(mc_ind.at(0)).momentum.x,mc.at(mc_ind.at(0)).momentum.y,mc.at(mc_ind.at(0)).momentum.z,mc.at(mc_ind.at(0)).mass);
      TLorentzVector rho2;
      rho2.SetXYZM(mc.at(mc_ind.at(1)).momentum.x,mc.at(mc_ind.at(1)).momentum.y,mc.at(mc_ind.at(1)).momentum.z,mc.at(mc_ind.at(1)).mass);
      TLorentzVector rho=rho1+rho2;
      cand.momentum.x = rho.Px();
      cand.momentum.y = rho.Py();
      cand.momentum.z = rho.Pz();
      cand.mass = rho.M();
      result.push_back(cand);
  }
  if (mc.at(mc_ind.at(0)).charge!=mc.at(mc_ind.at(2)).charge){
    edm4hep::MCParticleData cand;
    TLorentzVector rho1;
    rho1.SetXYZM(mc.at(mc_ind.at(0)).momentum.x,mc.at(mc_ind.at(0)).momentum.y,mc.at(mc_ind.at(0)).momentum.z,mc.at(mc_ind.at(0)).mass);
    TLorentzVector rho2;
    rho2.SetXYZM(mc.at(mc_ind.at(2)).momentum.x,mc.at(mc_ind.at(2)).momentum.y,mc.at(mc_ind.at(2)).momentum.z,mc.at(mc_ind.at(2)).mass);
    TLorentzVector rho=rho1+rho2;
    cand.momentum.x = rho.Px();
    cand.momentum.y = rho.Py();
    cand.momentum.z = rho.Pz();
    cand.mass = rho.M();
    result.push_back(cand);
  }
  if (mc.at(mc_ind.at(1)).charge!=mc.at(mc_ind.at(2)).charge){
    edm4hep::MCParticleData cand;
    TLorentzVector rho1;
    rho1.SetXYZM(mc.at(mc_ind.at(1)).momentum.x,mc.at(mc_ind.at(1)).momentum.y,mc.at(mc_ind.at(1)).momentum.z,mc.at(mc_ind.at(1)).mass);
    TLorentzVector rho2;
    rho2.SetXYZM(mc.at(mc_ind.at(2)).momentum.x,mc.at(mc_ind.at(2)).momentum.y,mc.at(mc_ind.at(2)).momentum.z,mc.at(mc_ind.at(2)).mass);
    TLorentzVector rho=rho1+rho2;
    cand.momentum.x = rho.Px();
    cand.momentum.y = rho.Py();
    cand.momentum.z = rho.Pz();
    cand.mass = rho.M();
    result.push_back(cand);
  }

  return result;
}

ROOT::VecOps::RVec<ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData>> build_rho(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
											      ROOT::VecOps::RVec<Vertexing::FCCAnalysesVertex> vertex,
											      ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> recop){

  ROOT::VecOps::RVec<ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData>> result;

  for (auto &p:in){
    ROOT::VecOps::RVec<edm4hep::ReconstructedParticleData> tmp;
    ROOT::VecOps::RVec<int> reco_ind = vertex.at(p.vertex).reco_ind;
    if (reco_ind.size()!=3)continue;
    //std::cout <<"new reco cand"<<std::endl;
    //for (size_t i=0; i<reco_ind.size();++i)std::cout <<"reco i="<<i<< " px="<<recop.at(reco_ind.at(i)).momentum.x<< " py="<<recop.at(reco_ind.at(i)).momentum.y<< " pz="<<recop.at(reco_ind.at(i)).momentum.z<<std::endl;

    if (recop[reco_ind.at(0)].charge!=recop[reco_ind.at(1)].charge){
      edm4hep::ReconstructedParticleData cand;
      TLorentzVector rho1;
      rho1.SetXYZM(recop.at(reco_ind.at(0)).momentum.x,recop.at(reco_ind.at(0)).momentum.y,recop.at(reco_ind.at(0)).momentum.z,recop.at(reco_ind.at(0)).mass);
      TLorentzVector rho2;
      rho2.SetXYZM(recop.at(reco_ind.at(1)).momentum.x,recop.at(reco_ind.at(1)).momentum.y,recop.at(reco_ind.at(1)).momentum.z,recop.at(reco_ind.at(1)).mass);
      TLorentzVector rho=rho1+rho2;
      cand.momentum.x = rho.Px();
      cand.momentum.y = rho.Py();
      cand.momentum.z = rho.Pz();
      cand.mass = rho.M();
      cand.energy = rho.E();
      tmp.push_back(cand);
      }
    if (recop[reco_ind.at(0)].charge!=recop[reco_ind.at(2)].charge){
      edm4hep::ReconstructedParticleData cand;
      TLorentzVector rho1;
      rho1.SetXYZM(recop.at(reco_ind.at(0)).momentum.x,recop.at(reco_ind.at(0)).momentum.y,recop.at(reco_ind.at(0)).momentum.z,recop.at(reco_ind.at(0)).mass);
      TLorentzVector rho2;
      rho2.SetXYZM(recop.at(reco_ind.at(2)).momentum.x,recop.at(reco_ind.at(2)).momentum.y,recop.at(reco_ind.at(2)).momentum.z,recop.at(reco_ind.at(2)).mass);
      TLorentzVector rho=rho1+rho2;
      cand.momentum.x = rho.Px();
      cand.momentum.y = rho.Py();
      cand.momentum.z = rho.Pz();
      cand.mass = rho.M();
      cand.energy = rho.E();
      tmp.push_back(cand);
    }
    if (recop[reco_ind.at(1)].charge!=recop[reco_ind.at(2)].charge){
      edm4hep::ReconstructedParticleData cand;
      TLorentzVector rho1;
      rho1.SetXYZM(recop.at(reco_ind.at(1)).momentum.x,recop.at(reco_ind.at(1)).momentum.y,recop.at(reco_ind.at(1)).momentum.z,recop.at(reco_ind.at(1)).mass);
      TLorentzVector rho2;
      rho2.SetXYZM(recop.at(reco_ind.at(2)).momentum.x,recop.at(reco_ind.at(2)).momentum.y,recop.at(reco_ind.at(2)).momentum.z,recop.at(reco_ind.at(2)).mass);
      TLorentzVector rho=rho1+rho2;
      cand.momentum.x = rho.Px();
      cand.momentum.y = rho.Py();
      cand.momentum.z = rho.Pz();
      cand.mass = rho.M();
      cand.energy = rho.E();
      tmp.push_back(cand);
    }

    result.push_back(tmp);
  }
  return result;
}

ROOT::VecOps::RVec<float> getFCCAnalysesComposite_anglethrust(ROOT::VecOps::RVec<FCCAnalysesComposite2> in,
								       ROOT::VecOps::RVec<float> thrust){
  ROOT::VecOps::RVec<float> result;
  TVector3 thrustvec(thrust.at(1),thrust.at(3),thrust.at(5));
  for (auto &p:in){
    TVector3 cand(p.particle.X(),p.particle.Y(),p.particle.Z());
    result.push_back(cand.Angle(thrustvec));
  }
  return result;
}

int has_anglethrust_emin(ROOT::VecOps::RVec<float> angle){
  for (auto &p:angle)
    if (cos(p)>0.)return 1;
  return -1;
}

int selTauCand(ROOT::VecOps::RVec<float> mass,
			         ROOT::VecOps::RVec<int> vertex_ind,
			         ROOT::VecOps::RVec<float> vertex_chi2){
  float bestchi2=9999999.;
  int indbestchi2=-999;
  for (size_t i = 0; i < mass.size(); ++i){
    if (mass.at(i)>2.)  continue;
    if (mass.at(i)<0.6) continue;
    if (vertex_chi2.at(vertex_ind.at(i))<0.) continue;
    if (vertex_chi2.at(vertex_ind.at(i))>10.) continue;
    //if (fabs(vertex_chi2.at(vertex_ind.at(i))-1.)<bestchi2)bestchi2=vertex_chi2.at(vertex_ind.at(i));
    if (vertex_chi2.at(vertex_ind.at(i)) < bestchi2) {bestchi2=vertex_chi2.at(vertex_ind.at(i)); indbestchi2=i;}

  }
  return indbestchi2;
}

int selTauCandTM(ROOT::VecOps::RVec<int> mcvertex,
			     ROOT::VecOps::RVec<int> truevertex,
			     int CandInd){

  int cand = mcvertex.at(CandInd);
  for (auto &p:truevertex)
    if (p==cand)return 1;
  return 0;

}

} // namespace FCCAnalyses::HeavyFlavour
