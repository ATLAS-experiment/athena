/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


  ////////////////////////////////////////////////////////////////
  //                                                            //
  //  Implementation of class TrackPropagationHelper            //
  //                                                            //
  //  Author: Thomas H. Kittelmann (Thomas.Kittelmann@cern.ch)  //
  //          Initial extrapolation code by Thijs Cornelissen   //
  //  Initial version: February 2008                            //
  //                                                            //
  ////////////////////////////////////////////////////////////////

#include "VP1TrackSystems/TrackPropagationHelper.h"
#include "GaudiKernel/ThreadLocalContext.h"
#include "TrkExInterfaces/IExtrapolator.h"
#include "TrkTrack/Track.h"
#include "TrkSurfaces/PlaneSurface.h"
#include "TrkParameters/TrackParameters.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include "VP1TrackSystems/VP1TrackSanity.h"
#include "TrkEventPrimitives/CurvilinearUVT.h"
#include "TrkVolumes/Volume.h"
#include "TrkVolumes/BoundarySurface.h"
#include "TrkVolumes/VolumeBounds.h"

#include "CLHEP/Units/PhysicalConstants.h"

#include "VP1Base/VP1QtUtils.h"
#include "VP1Base/VP1Msg.h"
#include <limits>
#include <memory>

namespace {
QString primaryExtrapolatorName = QStringLiteral("Trk::Extrapolator/AtlasExtrapolator");
QString fallbackExtrapolatorName;
}

void TrackPropagationHelper::setExtrapolatorNames(const QString& primary, const QString& analysisFallback)
{
  primaryExtrapolatorName = primary;
  fallbackExtrapolatorName = analysisFallback;
}

const QString& TrackPropagationHelper::defaultExtrapolatorName()
{
  return primaryExtrapolatorName;
}

const QString& TrackPropagationHelper::analysisFallbackName()
{
  return fallbackExtrapolatorName;
}

//____________________________________________________________________
class TrackPropagationHelper::Imp {
public:
  Imp(TrackPropagationHelper* tc)
    : theclass(tc),
    tracksanity(new VP1TrackSanity(tc?tc->systemBase():nullptr)),
      maxInDetr(1.1*CLHEP::m),
      maxInDetrsq(maxInDetr*maxInDetr),
      maxz(3.5*CLHEP::m),
    fallback_flydist(10.0*CLHEP::cm),
    showExtrapSurfaces(VP1QtUtils::environmentVariableIsOn("VP1_TRKSYS_SHOWEXTRAPSURFACES"))
  {
  }

  TrackPropagationHelper * theclass{};
  std::unique_ptr<VP1TrackSanity> tracksanity{};
  const double maxInDetr{};
  const double maxInDetrsq{};
  const double maxz{};
  const double fallback_flydist{};

  bool outsideIDVolume(const Amg::Vector3D& p) const {
    return fabs(p.z())>maxz||p.perp2()>maxInDetrsq;
  }

    //Fixme: These are similar to internal methods in InDetProjHelper in guideline system!!:
  void movePoint1ToZPlaneAndPoint2( Amg::Vector3D& p1, const Amg::Vector3D& p2, const double& z ) const;
  void movePoint1ToInfiniteCylinderAndPoint2( Amg::Vector3D&p1, const Amg::Vector3D&p2, const double& r ) const;

  bool makePointsNeutral_SinglePar( std::vector<Amg::Vector3D >& points, const Trk::Track* );
  bool extendToVolume(std::vector<Amg::Vector3D>& points,
                      const Trk::TrackParameters* start, Trk::IExtrapolator* extrapolator,
                      Trk::ParticleHypothesis hypo, const Trk::Volume& volume);
  bool addPointsBetweenParameters_Charged( std::vector<Amg::Vector3D >& points,
             const Trk::TrackParameters * par1, const Trk::TrackParameters * par2,
             Trk::IExtrapolator * extrapolator, Trk::ParticleHypothesis hypo );

    //Will create new track par:
  const Trk::TrackParameters * extrapolateToNewPar( Trk::IExtrapolator * extrapolator,
                const Trk::TrackParameters * prevpars,
                Trk::ParticleHypothesis hypo,
                const double& dist );
  //Granularity:
  static double maxPointDistSq(const Amg::Vector3D& /* p */){
      //Vertex region:
    /** all paths return the same number
    const double absz(fabs(p.z())), absrsq(p.perp2());
    if ( (absz<2.75*CLHEP::m) and (absrsq<(1.2*CLHEP::m)*(1.2*CLHEP::m)) ) {
      if ( (absz<0.67*CLHEP::m) and (absrsq<(0.16*CLHEP::m)*(0.16*CLHEP::m)) ) {
        return 2*CLHEP::cm;//inside pixel
      }
      return 2*CLHEP::cm;//ID outside pixel
    }
    **/
    return 2*CLHEP::cm;//Outside ID
  }

  std::vector<Trk::PlaneSurface> surfaces; //!< For debugging.
  bool showExtrapSurfaces;
};

std::vector<Trk::PlaneSurface>& TrackPropagationHelper::getExtrapolationSurfaces() const {
  return m_d->surfaces;
}

//____________________________________________________________________
void TrackPropagationHelper::Imp::movePoint1ToZPlaneAndPoint2( Amg::Vector3D& p1, const Amg::Vector3D& p2, const double& z ) const
{
  double dx(p2.x()-p1.x()), dy(p2.y()-p1.y()), dz(p2.z()-p1.z());
  if (dz==0.0) {
    theclass->message("movePoint1ToZPlaneAndPoint2 Error: Points have same z!!");
    return;
  }
  double s( (z-p1.z())/dz );
  // p1.set( p1.x()+dx*s, p1.y()+dy*s, z );
  p1[0]= p1.x()+dx*s;
  p1[1]= p1.y()+dy*s;
  p1[2]= z;

}

  //____________________________________________________________________
void TrackPropagationHelper::Imp::movePoint1ToInfiniteCylinderAndPoint2( Amg::Vector3D&p1, const Amg::Vector3D&p2, const double& r ) const
{
    //Fixme: what happens here if we don't cross? And how can we be sure
    //that we don't move FURTHER than the other point? (i.e. if the
    //infinite line with p1 and p2 crosses, but the segment p1p2 does
    //not!?
  double p1r(p1.perp());
  double dr(p2.perp()-p1r);
  if (dr==0.0) {
    theclass->message("movePoint1ToInfiniteCylinderAndPoint2 Error: Points have same r!!");
    return;
  }
  double s((r-p1r)/dr);
  double t(1.0-s);
  // p1.set( p1.x()*t + p2.x()*s, p1.y()*t + p2.y()*s, p1.z()*t + p2.z()*s );
  p1[0]= p1.x()*t + p2.x()*s;
  //p1[1]= p2.y()*s, p1.z()*t; original
  p1[1]= p1.y()*t + p2.y()*s; //sroe, compiler warning fix
  p1[2]= p1.z()*t + p2.z()*s;
}

  //____________________________________________________________________
TrackPropagationHelper::TrackPropagationHelper(IVP1System* sys )
  : VP1HelperClassBase(sys,"TrackPropagationHelper"), m_d(new Imp(this))
{
}

  //____________________________________________________________________
TrackPropagationHelper::~TrackPropagationHelper()
{
  delete m_d;
}

  //____________________________________________________________________
bool TrackPropagationHelper::makePointsNeutral( std::vector<Amg::Vector3D >& points, const Trk::Track* track )
{
  if (VP1Msg::verbose())
    messageVerbose("makePointsNeutral start");

  points.clear();
  if (!track) {
    message("makePointsNeutral called with null track pointer");
    return false;
  }
  const unsigned npars = track->trackParameters()->size();
  if (npars==0) {
    message("makePointsNeutral Error: No TrackParameters on track!");
    return false;
  }
  if (npars==1)
    return m_d->makePointsNeutral_SinglePar(points,track);

  points.reserve(track->trackParameters()->size());


  Trk::TrackStates::const_iterator tsos_iter = track->trackStateOnSurfaces()->begin();
  Trk::TrackStates::const_iterator tsos_end = track->trackStateOnSurfaces()->end();
  bool problems(false);
  for (; tsos_iter != tsos_end; ++tsos_iter) {
    if (!m_d->tracksanity->isSafe(*tsos_iter)) {
      problems = true;
      continue;
    }
    //if ((*tsos_iter)->materialEffectsOnTrack())
    //  continue;
    const Trk::TrackParameters* trackParam = (*tsos_iter)->trackParameters();
    if (!m_d->tracksanity->isSafe(trackParam)) {
      problems = true;
      continue;
    }
    points.push_back(trackParam->position());
  }
  if (problems) {
    messageDebug("makePointsNeutral WARNING: Track had one or more track parameters which is unsafe to use in job.");
    if (points.size()<2) {
      messageDebug("makePointsNeutral ERROR: Track did not have at least two safe parameters.");
      points.clear();
      return false;
    }
  }

  if (VP1Msg::verbose())
    messageVerbose("makePointsNeutral_SinglePar end");
  return true;
}

  //____________________________________________________________________
bool TrackPropagationHelper::Imp::makePointsNeutral_SinglePar( std::vector<Amg::Vector3D >& points, const Trk::Track* track )
{
  if (VP1Msg::verbose())
    theclass->messageVerbose("makePointsNeutral_SinglePar start");
  points.clear();
  const Trk::TrackParameters * par = *(track->trackParameters()->begin());
  if (!tracksanity->isSafe(par)) {
    theclass->messageDebug("makePointsNeutral_SinglePar called with unsafe track parameter");
    return false;
  }
  Amg::Vector3D u(par->momentum().unit());
  Amg::Vector3D a(par->position()),b;
  if (outsideIDVolume(a)) {
      //We start outside. We just add fallback_flydist. (fixme: warn?)
    b = a +fallback_flydist*u;
  } else {
      //Make a second point, where trajectory hits maxInDetr,maxz
    b = a +999*CLHEP::m*u;
    if (b.z()<-maxz)
      movePoint1ToZPlaneAndPoint2( b, a, -maxz );
    else
      if (b.z()>maxz)
  movePoint1ToZPlaneAndPoint2( b, a, maxz );
    if (b.perp2()>maxInDetrsq)
      movePoint1ToInfiniteCylinderAndPoint2( b,a, maxInDetr );
  }
  points.reserve(2);
  points.push_back(a);
  points.push_back(b);
  if (VP1Msg::verbose())
    theclass->messageVerbose("makePointsNeutral_SinglePar (single track parameter) end");
  return true;
}

  //____________________________________________________________________
bool TrackPropagationHelper::makePointsCharged( std::vector<Amg::Vector3D >& points, const Trk::Track* track,
            Trk::IExtrapolator * extrapolator, Trk::ParticleHypothesis hypo, bool useMEOT,const Trk::Volume* volume )
{
  if (VP1Msg::verbose())
    messageVerbose("makePointsCharged start with hypo="+str(hypo)+", useMEOT="+str(useMEOT)+", volume=" +str(volume));
  // if (volume) std::cout<<volume->volumeBounds()<<std::endl;
    ///////////////////////////////////////////////////////////////
    //  Clear input points, check/sanitise input and initialise  //
    ///////////////////////////////////////////////////////////////

  points.clear();
  if (!extrapolator) {
    message("makePointsCharged ERROR: Null extrapolator tool provided!");
    return false;
  }
  if (!track) {
    message("makePointsCharged ERROR: Called with null track pointer");
    return false;
  }
  const unsigned npars = track->trackParameters()->size();
  if (npars==0) {
    message("makePointsCharged ERROR: No TrackParameters on track!");
    return false;
  }
  if (npars==1) {
    const Trk::TrackParameters* start = track->trackParameters()->front();
    if (volume && m_d->tracksanity->isSafe(start) && !m_d->outsideIDVolume(start->position())) {
      points.push_back(start->position());
      if (m_d->extendToVolume(points, start, extrapolator, hypo, *volume))
        return true;
    }
    return makePointsFromParameters(points, start, extrapolator, hypo);
  }

  points.reserve(npars);//At least we need this.
    //Add a point for each parameter, and add extra points between them where appropriate.
  Trk::TrackStates::const_iterator tsos_iter = track->trackStateOnSurfaces()->begin();
  Trk::TrackStates::const_iterator tsos_end = track->trackStateOnSurfaces()->end();
  const Trk::TrackParameters* prevpar(nullptr);
  const Trk::TrackParameters* trackParam(nullptr);
  bool problems(false);
  for (; tsos_iter != tsos_end; ++tsos_iter) {
    if (!m_d->tracksanity->isSafe(*tsos_iter))
      continue;
    if ((*tsos_iter)->measurementOnTrack()==nullptr && ( (*tsos_iter)->materialEffectsOnTrack()&&!useMEOT ) )
      continue;
    trackParam = (*tsos_iter)->trackParameters();
    if (!m_d->tracksanity->isSafe(trackParam))
      continue;
    if (!prevpar) {
        //first time.
      prevpar = trackParam;
      points.push_back(prevpar->position());
      continue;
    }
    if (!m_d->addPointsBetweenParameters_Charged(points,prevpar,trackParam,extrapolator,hypo))
      problems = true;
    points.push_back(trackParam->position());
    prevpar = trackParam;
  }

  if (problems)
    messageDebug("WARNING: Problems encountered adding point(s) between track parameters");

  // Only tracks ending inside the inner detector are eligible for extension.
  if (volume && prevpar && !m_d->outsideIDVolume(prevpar->position()))
    m_d->extendToVolume(points, prevpar, extrapolator, hypo, *volume);

  if (VP1Msg::verbose())
    messageVerbose("makePointsCharged end with "+str(points.size())+"points");
  return true;
}

//____________________________________________________________________
bool TrackPropagationHelper::Imp::extendToVolume(
    std::vector<Amg::Vector3D>& points, const Trk::TrackParameters* start, Trk::IExtrapolator* extrapolator,
    Trk::ParticleHypothesis hypo, const Trk::Volume& volume)
{
  theclass->messageVerbose("Extending to Volume");
  const EventContext& ctx = Gaudi::Hive::currentContext();
  const auto boundaries = const_cast<Trk::VolumeBounds&>(volume.volumeBounds())
    .decomposeToSurfaces(volume.transform());
  const auto pointCount = points.size();
  std::size_t intersections = 0;
  QStringList surfaceErrors;

  for (std::size_t i = 0; i < boundaries.size(); ++i) {
    try {
      const auto target = extrapolator->extrapolate(ctx, *start, *boundaries[i],
                                                   Trk::alongMomentum, true, hypo);
      if (!target)
        continue;

      ++intersections;
      if (addPointsBetweenParameters_Charged(points, start, target.get(), extrapolator, hypo)) {
        points.push_back(target->position());
        theclass->messageVerbose("Extrapolation succeeded");
        return true;
      }
    } catch (const std::runtime_error& error) {
      surfaceErrors << QStringLiteral("surface %1: %2").arg(i + 1).arg(error.what());
    }
    points.resize(pointCount);
  }

  const QString warning = QStringLiteral("WARNING: The extrapolator could not extend a track to the selected destination.");
  theclass->message(warning + QStringLiteral(" See the terminal for details."));

  std::ostringstream details;
  details << VP1Msg::prefix_msg() << " [TrackPropagationHelper]: " << warning.toStdString()
          << " Target bounds: " << volume.volumeBounds()
          << " | Start (x, y, z) [mm]: " << start->position().transpose()
          << " | Particle hypothesis: " << hypo
          << " | Target intersections: " << intersections << '/' << boundaries.size() << ". ";
  if (boundaries.empty())
    details << "The target volume has no boundary surfaces.";
  else if (intersections == 0)
    details << "No boundary surface could be reached along the track momentum.";
  else
    details << "An intersection was found, but no extension segment was sampled successfully.";
  if (!surfaceErrors.empty())
    details << " Extrapolator exceptions: " << surfaceErrors.join(QStringLiteral("; ")).toStdString();
  std::cerr << details.str() << std::endl;
  return false;
}

  //____________________________________________________________________
const Trk::TrackParameters * TrackPropagationHelper::Imp::extrapolateToNewPar( Trk::IExtrapolator * extrapolator,
                         const Trk::TrackParameters * prevpars,
                         Trk::ParticleHypothesis hypo,
                         const double& dist )
{
  if (!prevpars||!extrapolator)
    return nullptr;

  Trk::CurvilinearUVT uvt(prevpars->momentum().unit());


  Amg::Transform3D  t(uvt.curvU(),uvt.curvV(),uvt.curvT(), prevpars->position()+(prevpars->momentum().unit()*dist));

  Trk::PlaneSurface surf(t);


  if (showExtrapSurfaces) surfaces.push_back(surf);


  const Trk::TrackParameters *newpars(nullptr);
  try {
    newpars = extrapolator->extrapolate(Gaudi::Hive::currentContext(),
                                        *prevpars,
                                        surf,
                                        Trk::alongMomentum,false,hypo).release(); // change this to extrapolate current param to surface.
  } catch (const std::runtime_error& e) {
    theclass->message("Failure trying to use extrapolator for track (Exception thrown: " + QString(e.what())+")");
    return nullptr;
  }
  if (!newpars) {
    theclass->message("Failure trying to use extrapolator for track");
    return nullptr;
  }
  if (!newpars) {
    theclass->message("Failure trying to use extrapolator for track");
    return nullptr;
  }
  return newpars;
}

bool TrackPropagationHelper::showExtrapolationSurfaces() const {
  return m_d->showExtrapSurfaces;
}


  //____________________________________________________________________
bool TrackPropagationHelper::makePointsFromParameters(std::vector<Amg::Vector3D>& points,
                                                      const Trk::TrackParameters* start,
                                                      Trk::IExtrapolator* extrapolator,
                                                      Trk::ParticleHypothesis hypothesis)
{
  points.clear();
  if (!extrapolator || !m_d->tracksanity->isSafe(start) || !start->position().allFinite()
      || !start->momentum().allFinite() || start->momentum().squaredNorm() == 0)
    return false;

  points.reserve(20);
  points.push_back(start->position());
  const bool startsOutsideID = m_d->outsideIDVolume(start->position());
  const Trk::TrackParameters* previous = start;
  std::unique_ptr<const Trk::TrackParameters> current;
  double distance = 0;
  while (distance < 2 * CLHEP::m) {
    std::unique_ptr<const Trk::TrackParameters> next(m_d->extrapolateToNewPar(
        extrapolator, previous, hypothesis, m_d->maxPointDistSq(previous->position())));
    if (!m_d->tracksanity->isSafe(next.get()))
      break;

    const double step = (next->position() - previous->position()).mag();
    if (!std::isfinite(step) || step <= 0)
      break;
    distance += step;
    points.push_back(next->position());
    if (!startsOutsideID && m_d->outsideIDVolume(next->position()))
      break;
    current = std::move(next);
    previous = current.get();
  }

  if (points.size() < 2) {
    points.clear();
    return false;
  }
  return true;
}

  //____________________________________________________________________
bool TrackPropagationHelper::Imp::addPointsBetweenParameters_Charged( std::vector<Amg::Vector3D >& points,
                      const Trk::TrackParameters * par1, const Trk::TrackParameters * par2,
                      Trk::IExtrapolator * extrapolator, Trk::ParticleHypothesis hypo )
{
  double distbetween = sqrt((par2->position()-par1->position()).mag2());
  if (distbetween<0.001) {
    theclass->messageVerbose("TrackPropagationHelper::Imp::addPointsBetweenParameters_Charged: parameters on top of each other. Skip, but no error.");
    return true;
  }
  // theclass->messageVerbose("TrackPropagationHelper::Imp::addPointsBetweenParameters_Charged: par1="
  //   +str(par1->position())+", par2=" +str(par2->position())+", dist="+str(distbetween));

  Amg::Vector3D p2(par2->position());
  const Trk::TrackParameters * prevpars = par1;

  double olddistsq(1.0e99);
  double distadded(0);
  const double maxdistadded = std::max(2*CLHEP::m,(par1->position()-p2).mag()*1.5);
  while ( (prevpars->position()-p2).mag()> maxPointDistSq(prevpars->position()) && distadded<maxdistadded ) {

    // theclass->messageVerbose("distadded: "+str(distadded)+", distance left="+str(sqrt((prevpars->position()-p2).mag2()))+", jump="+str(maxPointDistSq(prevpars->position())));
    const Trk::TrackParameters * newpars = extrapolateToNewPar( extrapolator, prevpars, hypo, maxPointDistSq(prevpars->position()) );
    if (!newpars){
      if (prevpars!=par1)
        delete prevpars;
      if (VP1Msg::verbose())
        theclass->messageVerbose("TrackPropagationHelper::Imp::addPointsBetweenParameters_Charged: Extrapolation failed.");
      return false;
    }
    const double distsq = (par2->position()-newpars->position()).mag2();
    if (distsq>olddistsq) {
      if (prevpars!=par1)
        delete prevpars;
      delete newpars;
      if (VP1Msg::verbose())
        theclass->messageVerbose("TrackPropagationHelper::Imp::addPointsBetweenParameters_Charged: distq("+str(distsq)+")>olddistsq ("+str(olddistsq)+") so overshot?");
      return false;
    }
    olddistsq = distsq;
      //     if ((prevpars->position()-newpars->position()).mag2() > 4*maxpointdistsq) {
      //       delete newpars;
      //       return false;
      //     }
    points.push_back(newpars->position());
    distadded += (newpars->position()-prevpars->position()).mag();
    if (prevpars!=par1)
      delete prevpars;
    prevpars = newpars;
  }
  if (prevpars!=par1)
    delete prevpars;
  return (distadded<maxdistadded);
}
