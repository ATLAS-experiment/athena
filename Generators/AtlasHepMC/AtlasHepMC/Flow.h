/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/* Author: Andrii Verbytskyi andrii.verbytskyi@mpp.mpg.de */

#ifndef ATLASHEPMC_FLOW_H
#define ATLASHEPMC_FLOW_H
#include <type_traits>
#include "HepMC3/Attribute.h"
#include "HepMC3/GenParticle.h"
#include "AtlasHepMC/AttributeNames.h"
namespace HepMC {
typedef std::shared_ptr<HepMC3::VectorIntAttribute> Flow;
template <class T, std::enable_if_t<std::is_same<T, HepMC3::GenParticlePtr>::value || std::is_same<T, HepMC3::ConstGenParticlePtr>::value, bool > = true>
inline int flow(const T& p, int i) {
    std::shared_ptr<HepMC3::IntAttribute> f = p->template attribute<HepMC3::IntAttribute>("flow" + std::to_string(i));  if (f) return f->value();
    std::shared_ptr<HepMC3::VectorIntAttribute> vf = p->template attribute<HepMC3::VectorIntAttribute>(HepMCStr::flows);  if (vf) if (0 < i && i < (int)(vf->value().size())) return vf->value().at(i);
    return 0;
}
template <class T, std::enable_if_t<std::is_same<T, HepMC3::GenParticlePtr>::value || std::is_same<T, HepMC3::ConstGenParticlePtr>::value, bool > = true>
inline Flow flow(const T& p) {
    std::shared_ptr<HepMC3::VectorIntAttribute> vf = p->template attribute<HepMC3::VectorIntAttribute>(HepMCStr::flows);
    if (vf)  return vf;

    std::vector<int> fl;
    for (int i = 1; i <= 10; i++) {
        std::shared_ptr<HepMC3::IntAttribute> f = p->template attribute<HepMC3::IntAttribute>("flow" + std::to_string(i));  if (f) fl.push_back(i); else break;
    }
    return std::make_shared<HepMC3::VectorIntAttribute>(fl);
}
template<class T> void  set_flow(T& a,  Flow fl) {
    if (fl) a->add_attribute(HepMCStr::flows, std::make_shared<HepMC3::VectorIntAttribute>(*fl));
}
}
#endif
