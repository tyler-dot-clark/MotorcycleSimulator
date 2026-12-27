#pragma once

#include "County.h"

struct FWheelContact;

namespace CountySurface
{
    enum class EKind : uint8 { None, Asphalt, Gravel, Grass, Water, Outside };

    struct FHit
    {
        bool bValid = false;
        double Z = 0.;
        double Grip = 0.;
        FVector Normal = FVector::UpVector;
        EKind Kind = EKind::None;
        FCountyPosition Road;
#if WITH_EDITOR
        // Read-only provenance for comparison traces. Never drives contact.
        int32 WitnessFace = INDEX_NONE;
#endif
    };

    // Metres in county space. Valid indicates solid ground, independent of contact distance.
    // Water returns its free surface in Z. Road identity is only for navigation.
    FHit Query(FVector P, FVector Forward, const FCountyPosition& Last);
    void Sample(FVector P, FVector Forward, const FCountyPosition& Last,
        FWheelContact& Contact, FHit& Front, FHit& Rear);
}
