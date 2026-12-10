#ifndef FCCANALYSES_TRACKS_H
#define FCCANALYSES_TRACKS_H

#include "TVector3.h"

// Standard library
#include <cmath>
#include <vector>

// EDM4hep
#include "edm4hep/RecDqdxData.h"
#include "edm4hep/TrackData.h"
#include "edm4hep/TrackState.h"
#include "edm4hep/TrackerHit3DData.h"

// FCCAnalyses

// Standard library
#include "vector"
// ROOT
#include "ROOT/RVec.hxx"
// EDM4hep
#include "edm4hep/RecDqdxData.h"

namespace FCCAnalyses {
/**
 * Utilities for the EDM4hep::Track objects and collections.
 */
namespace Tracks {
/**
 * @brief Adjusted utility class to invert the relations between RecDqdx and
 * Track.
 *
 * This is adjusted version of `edm4hep::TrackPIDHandler` able to work with
 * ROOT::VecOps::RVec<*Data> versions of the EDM4hep collections.
 *
 * Original can be found here:
 * https://github.com/key4hep/EDM4hep/blob/main/utils/include/edm4hep/utils/TrackUtils.h#L12
 */
class TrackDqdxHandler {
  using TrackMapT = std::multimap<size_t, edm4hep::RecDqdxData>;

  TrackMapT m_trackDqMap{}; ///< The internal map from tracks to RecDqdx
public:
  /**
   *  @brief Add the information from the collections to the handler
   *
   *  @param[in dQdxColl           Collection of all dQdx objects in the event
   * (e.g. EFlowTrack_dNdx).
   *  @param[in] dQdxTrackIndexes  Track indexes corresponding to the dQdx
   * record (e.g. _EFlowTrack_dNdx_track.index).
   */
  void addColl(const ROOT::VecOps::RVec<edm4hep::RecDqdxData> &dQdxColl,
               const ROOT::VecOps::RVec<size_t> &dQdxTrackIndexes);

  /// Get all RecDqdxData objects for a given track
  ROOT::VecOps::RVec<edm4hep::RecDqdxData>
  getDqdxObjects(const size_t trackIndex) const;

  /// Get all dQdx values for a given track
  ROOT::VecOps::RVec<float> getDqdxValues(const size_t trackIndex) const;
};

/**
 * Creates an instance of TrackDqdxHandler.
 *
 *  @param[in dQdxColl           Collection of all dQdx objects in the event
 * (e.g. EFlowTrack_dNdx).
 *  @param[in] dQdxTrackIndexes  Track indexes corresponding to the dQdx record
 * (e.g. _EFlowTrack_dNdx_track.index).
 */
TrackDqdxHandler
createTrackDqdxHandler(const ROOT::VecOps::RVec<edm4hep::RecDqdxData> &dQdxColl,
                       const ROOT::VecOps::RVec<size_t> &dQdxTrackIndexes);

} // namespace Tracks
} // namespace FCCAnalyses

namespace FCCAnalyses::Tracks {
/**
 * @brief Make a collection of TrackStates from only the Trackstates at (0,0,0).
 *
 * Indented for FullSim samples.
 */
ROOT::VecOps::RVec<edm4hep::TrackState>
TrackStates_at_IP(const ROOT::VecOps::RVec<edm4hep::TrackData> &inTracks,
                  const ROOT::VecOps::RVec<edm4hep::TrackState> &trackStates);

/// returns the subset of tracks that are common to two collections
ROOT::VecOps::RVec<edm4hep::TrackState>
Intersection(const ROOT::VecOps::RVec<edm4hep::TrackState> &Col1,
             const ROOT::VecOps::RVec<edm4hep::TrackState> &Col2);

/// removes a subset of tracks from a large collection
ROOT::VecOps::RVec<edm4hep::TrackState>
Remove(const ROOT::VecOps::RVec<edm4hep::TrackState> &Subset,
       const ROOT::VecOps::RVec<edm4hep::TrackState> &LargerCollection);

/// Merge two collections of tracks
ROOT::VecOps::RVec<edm4hep::TrackState>
Merge(const ROOT::VecOps::RVec<edm4hep::TrackState> &Col1,
      const ROOT::VecOps::RVec<edm4hep::TrackState> &Col2);

/**
 * @brief Indices of subset tracks, in the full tracks collection.
 */
ROOT::VecOps::RVec<int>
get_indices(const ROOT::VecOps::RVec<edm4hep::TrackState> &someTrackStates,
            const ROOT::VecOps::RVec<edm4hep::TrackState> &allTrackStates);

/// the lengths of a subset of tracks - passed as a vector of indices of these
/// tracks in the full tracks collection
ROOT::VecOps::RVec<float>
tracks_length(const ROOT::VecOps::RVec<int> &track_indices,
              const ROOT::VecOps::RVec<float> &length);

ROOT::VecOps::RVec<float>
tracks_length(const ROOT::VecOps::RVec<edm4hep::TrackState> &some_tracks,
              const ROOT::VecOps::RVec<edm4hep::TrackState> &FullTracks,
              const ROOT::VecOps::RVec<float> &length);

/// the TOF times in ps (times of the hit at the calo entrance )
ROOT::VecOps::RVec<float> tracks_TOF(
    const ROOT::VecOps::RVec<int> &track_indices,
    const ROOT::VecOps::RVec<edm4hep::TrackData> &trackdata, // Eflowtrack
    const ROOT::VecOps::RVec<edm4hep::TrackerHit3DData> &trackerhits);

ROOT::VecOps::RVec<float> tracks_TOF(
    const ROOT::VecOps::RVec<edm4hep::TrackState> &some_tracks,
    const ROOT::VecOps::RVec<edm4hep::TrackState> &FullTracks,
    const ROOT::VecOps::RVec<edm4hep::TrackData> &trackdata, // Eflowtrack
    const ROOT::VecOps::RVec<edm4hep::TrackerHit3DData> &trackerhits);

/**
 * @brief Obtain dNdx values for specified track state indices.
 *
 * @param[in] trackStateIndices  full track states collection of the event.
 * @param[in] trackColl          full track collection of the event (e.g.
 * EFlowtrack)
 * @param[in] dNdxHandler        instance of a
 * FCCAnalyses::Tracks::TrackDqdxHandler.
 */
ROOT::VecOps::RVec<float>
tracks_dNdx(const ROOT::VecOps::RVec<int> &trackStateIndices,
            const ROOT::VecOps::RVec<edm4hep::TrackData> &trackColl,
            const FCCAnalyses::Tracks::TrackDqdxHandler &dNdxHandler);

/**
 * @brief Obtain dNdx values for selected subset of track states.
 *
 * @param[in] someTrackStates   selected track states.
 * @param[in] allTrackStates    full track states collection of the event.
 * @param[in] trackColl         full track collection of the event (e.g.
 * EFlowtrack)
 * @param[in] dNdxHandler       instance of a Tracks::TrackDqdxHandler.
 */
ROOT::VecOps::RVec<float>
tracks_dNdx(const ROOT::VecOps::RVec<edm4hep::TrackState> &someTrackStates,
            const ROOT::VecOps::RVec<edm4hep::TrackState> &allTrackStates,
            const ROOT::VecOps::RVec<edm4hep::TrackData> &tracksColl,
            const FCCAnalyses::Tracks::TrackDqdxHandler &dNdxHandler);
} // namespace FCCAnalyses::Tracks

namespace FCCAnalyses::Tracks {

  float get_d0(TVector3 x, TVector3 p);
  float get_z0(TVector3 x, TVector3 p);

  ROOT::VecOps::RVec<float> get_trackd0(ROOT::VecOps::RVec<edm4hep::TrackState> in);
  ROOT::VecOps::RVec<float> get_trackz0(ROOT::VecOps::RVec<edm4hep::TrackState> in);

} // namespace FCCAnalyses::Tracks

#endif /* FCCANALYSES_TRACKS_H */
