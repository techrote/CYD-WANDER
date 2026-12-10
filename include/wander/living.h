#pragma once
#include "wander/hidden.h"

namespace wander {
extern const HiddenReachDef kLivingReaches[kLivingRegionCount];
// These bounded lookups are shared by movement, maps, save validation and
// visual feedback. Existing Hidden Ways content/state meanings stay intact.
uint16_t explorationFound(const Progress& progress,unsigned region);
uint16_t explorationRoutes(const Progress& progress,unsigned region);
uint16_t livingOpenEdges(const Progress& progress,unsigned region);
bool validateLivingContent();
bool validateLivingState(const Progress& progress);
Interaction livingNearby(const Progress& progress);
Event livingInteract(Progress& progress);
MechanismView livingMechanism(const Progress& progress);
Event livingChoose(Progress& progress,unsigned choice);
unsigned livingObjectiveRegion(const Progress& progress);
unsigned livingObjectiveSite(const Progress& progress);
uint8_t livingVisualState(const Progress& progress);
bool millPowered(const Progress& progress);
bool gardensWatered(const Progress& progress);
} // namespace wander
