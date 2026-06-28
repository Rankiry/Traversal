// Fill out your copyright notice in the Description page of Project Settings.


#include "TraversalStatics.h"

#include "TraversalTargetComponent.h"



FLedgeDetectionResult UTraversalStatics::FindLedge(
    const UObject* WorldContext,
    const FLedgeDetectionQuery& Query,
    ECollisionChannel Channel,
    const TArray<AActor*>& IgnoreActors,
    bool           bDrawDebug,
    float          DebugDrawTime)
{
    FLedgeDetectionResult Result;

    if (!WorldContext)
    {
        return Result;
    }
    
    const UWorld* World = WorldContext->GetWorld();
    if (!World || Query.StepCount < 1)
    {
        return Result;
    }

    const FVector MarchAxis = Query.MarchDirection.GetSafeNormal();
    const FVector ProbeAxis = Query.ProbeDirection.GetSafeNormal();
    if (MarchAxis.IsNearlyZero() || ProbeAxis.IsNearlyZero())
    {
        return Result;
    }

    FCollisionQueryParams Params(SCENE_QUERY_STAT(FindLedge), false);
    Params.AddIgnoredActors(IgnoreActors);

    const float StepSize = Query.MarchDistance / Query.StepCount;
    const FVector ProbeOffset = ProbeAxis * Query.ProbeDistance;

    // --- March: find the edge against the plane set by the first hit ---
    bool      bHadAnySurfaceHit = false;
    float     BaselineDist = 0.f;        // distance along probe at first hit = the plane
    FHitResult LastHit;                  // last hit still on the plane (the edge point)
    bool      bHasAnyEdge = false;

    for (int32 i = 0; i <= Query.StepCount; ++i)
    {
        const FVector ProbeStart = Query.MarchStart + MarchAxis * (StepSize * i);
        const FVector ProbeEnd   = ProbeStart + ProbeOffset;

        FHitResult Hit;
        const bool bHit = World->LineTraceSingleByChannel(
            Hit, ProbeStart, ProbeEnd, Channel, Params);

        if (bDrawDebug)
        {
            DrawDebugLine(World, ProbeStart, ProbeEnd,bHit ? FColor::Green : FColor::Red, false, DebugDrawTime, 0, 1.f);
        }

        if (!bHit)
        {
            // No hit after being on the plane -> surface ended -> edge.
            if (bHadAnySurfaceHit)
            {
                bHasAnyEdge = true;
                break;
            }
            
            continue; // not on a surface yet
        }
        
        if (!bHadAnySurfaceHit)
        {
            // First contact sets the plane.
            bHadAnySurfaceHit   = true;
            BaselineDist = Hit.Distance; // set base distance as pivot value for tolerances
            LastHit      = Hit;
            continue;
        }

        const float Drift = Hit.Distance - BaselineDist; // + = fell (further), - = rose (closer)
        if (Drift < -Query.ContinuityTolerance)
        {
            // Surface rose toward the probe -> cliff -> discard entire query.
            return Result;
        }
        if (Drift > Query.ContinuityTolerance)
        {
            // Surface fell beyond tolerance -> treat as the edge.
            bHasAnyEdge = true;
            break;
        }

        // Within tolerance -> still on the plane.
        LastHit = Hit;
    }

    if (!bHasAnyEdge)
    {
        return Result; // marched the full span still on the plane -> no edge in range
    }

    
    // --- Confirm trace: orthogonal probe onto the surface for true depth + normal ---
    // Fire from just past the edge, opposite the march, back onto the surface.
    const FVector LedgeTopTraceStart = LastHit.ImpactPoint + MarchAxis * StepSize + ProbeAxis * Query.ConfirmationTraceOffset; // Last impact + UP * size step * Forward * kStep - looking around the corner
    const FVector LedgeTopTraceEnd   = LedgeTopTraceStart + (MarchAxis * -StepSize);

    FHitResult LedgeTopHit;
    const bool bLedgeTopTraceSuccess = World->LineTraceSingleByChannel(LedgeTopHit, LedgeTopTraceStart, LedgeTopTraceEnd, Channel, Params);

    if (bDrawDebug)
    {
        DrawDebugLine(World, LedgeTopTraceStart, LedgeTopTraceEnd, bLedgeTopTraceSuccess ? FColor::Green : FColor::Red, false, DebugDrawTime, 0, 1.f);
    }

    if (!bLedgeTopTraceSuccess)
    {
        return Result; //No thickness
    }

    // Building a corner — denoise normals by projecting onto their meaningful planes.
    const FVector Tangent       = (MarchAxis ^ ProbeAxis).GetSafeNormal();
    const FVector FaceNormalFlat    = FVector::VectorPlaneProject(LastHit.Normal,     MarchAxis).GetSafeNormal();
    const FVector SurfaceNormalFlat = FVector::VectorPlaneProject(LedgeTopHit.Normal, Tangent).GetSafeNormal();

    const FPlane FrontPlane   (LastHit.ImpactPoint,     FaceNormalFlat);
    const FPlane SurfacePlane (LedgeTopHit.ImpactPoint, SurfaceNormalFlat);
    const FPlane ScanPlane    (LastHit.ImpactPoint,     Tangent);
    

    FVector Corner;
    if (!FMath::IntersectPlanes3(Corner, FrontPlane, SurfacePlane, ScanPlane))
    {
        return Result;
    }

    Result.bFound           = true;
    Result.CornerLocation   = Corner;
    Result.SurfaceHitNormal = SurfaceNormalFlat;
    Result.FaceHitNormal    = FaceNormalFlat;
    Result.FrontFaceHit     = LastHit;
    Result.TopSurfaceHit    = LedgeTopHit;

    if (bDrawDebug)
    {
        DrawDebugSphere(World, Corner, 6.f, 10, FColor::Yellow, false, DebugDrawTime);
       // DrawDebugSphere(World, LedgeTopHit.ImpactPoint, 4.f, 8, FColor::Cyan, false, DebugDrawTime);
    }

    return Result;
}







FAscendAttemptResult UTraversalStatics::FindAscendData(
    const UObject* WorldContext,
    const FVector& FeetLocation,
    const FVector& UpDirection,
    const FVector& ForwardDirection,
    float          CapsuleRadius,
    float          CapsuleHalfHeight,
    const FAscendAttemptParams& Config,
    ECollisionChannel Channel,
    const TArray<AActor*>& IgnoreActors,
    bool           bDrawDebug,
    float          DebugDrawTime)
{
    FAscendAttemptResult Out;

    if (!WorldContext)
    {
        return Out;
    }

    const UWorld* World = WorldContext->GetWorld();
    if (!World)
    {
        return Out;
    }

    const FVector AttemptUp  = UpDirection.GetSafeNormal();
    const FVector AttemptForward = ForwardDirection.GetSafeNormal();
    if (AttemptUp.IsNearlyZero() || AttemptForward.IsNearlyZero())
    {

                if (bDrawDebug)
                {
                    GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Ascent :Invalid Directions"));
                }
        
        return Out;
    }

    const FCollisionShape Capsule = FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight);

    FCollisionQueryParams Params(SCENE_QUERY_STAT(FindAscend), false);
    Params.AddIgnoredActors(IgnoreActors);

    // --- Phase 1: approach sweep forward -> wall + feet against it ---
    const FVector ApproachStart = FeetLocation + AttemptUp * CapsuleHalfHeight;
    const FVector ApproachEnd   = ApproachStart + AttemptForward * Config.ApproachReach;

    FHitResult ApproachHit;
    const bool bApproachHitSuccess = World->SweepSingleByChannel(ApproachHit, ApproachStart, ApproachEnd, FQuat::Identity, Channel, Capsule, Params);


    bool SweepSuccess = bApproachHitSuccess && !ApproachHit.bStartPenetrating;
    
    if (bDrawDebug)
    {
        DrawDebugLine(World, ApproachStart, ApproachEnd,bApproachHitSuccess ? FColor::Green : FColor::Red, false, DebugDrawTime, 0, 1.f);

        FColor DebugCapsuleColor = SweepSuccess ? FColor::Green : FColor::Red;
        FVector DebugCapsuleLocation = SweepSuccess ? ApproachHit.Location : (ApproachHit.bStartPenetrating ? ApproachStart : ApproachEnd) ;
        DrawDebugCapsule(World, DebugCapsuleLocation, CapsuleHalfHeight, CapsuleRadius,FQuat::Identity, DebugCapsuleColor, false, DebugDrawTime);
        
    }

    // Ignore on No Hit or Penetration
    if (!bApproachHitSuccess || ApproachHit.bStartPenetrating)
    {
        if (bDrawDebug)
        {
            GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Ascend : No Approach Target Hit"));
        }
        
        return Out;
    }

    const FVector ApproachFeet = ApproachHit.Location - AttemptUp * CapsuleHalfHeight;
    const FVector WallNormal   = ApproachHit.ImpactNormal;

    // --- Angle gate: approach ---
    {
        const float Dot = FVector::DotProduct(AttemptForward, -WallNormal.GetSafeNormal2D());
        if (Dot < FMath::Cos(FMath::DegreesToRadians(Config.MaxApproachAngle)))
        {

            if (bDrawDebug)
            {
                GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Ascend: Approach angle out of limits"));
            }
            
            return Out;
        }
    }
    
    // --- Phase 2: march UP the face over the [MinHeight, MaxHeight] band ->
    //     front ledge (hit->miss at top edge). Band enforces height limits;
    //     a ledge outside it simply isn't scanned, so no separate height gate.
    FLedgeDetectionQuery Query;
    Query.MarchStart          = ApproachFeet + AttemptUp * Config.MinHeight;
    Query.MarchDirection      = AttemptUp;
    Query.MarchDistance       = Config.MaxHeight - Config.MinHeight;
    
 
    Query.ProbeDirection      = AttemptForward;

    // // TODO we probably need to decide later, where its better to march , toward face , or use attmpt direction , technically with presetup object , you might want predictable approach aligned witn thenormal
    Query.ProbeDistance       = CapsuleRadius / FMath::Cos(FMath::DegreesToRadians(Config.MaxApproachAngle)) + 10.f; //trying to stay within reach
    Query.StepCount           = Config.StepCount;
    Query.ContinuityTolerance = Config.ContinuityTolerance;
 

    const FLedgeDetectionResult FrontLedge = FindLedge(WorldContext, Query, Channel, IgnoreActors, bDrawDebug, DebugDrawTime);
    if (!FrontLedge.bFound)
    {

        
        if (bDrawDebug)
        {
            GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Ascend: No Ledge"));
        }
        
        return Out;
    }

    Out.bValid       = true;
    Out.ApproachFeet = ApproachFeet;
    Out.FrontLedge   = FrontLedge;
    Out.ApproachHit      = ApproachHit;
    return Out;
}

FDescendAttemptResult UTraversalStatics::FindDescendData(
    const UObject* WorldContext,
    const FVector& FeetLocation,
    const FVector& UpDirection,
    const FVector& ForwardDirection,
    float          CapsuleRadius,
    float          CapsuleHalfHeight,
    const FDescendAttemptParams& Config,
    ECollisionChannel Channel,
    const TArray<AActor*>& IgnoreActors,
    const TArray<AActor*>& SweepIgnoreActors,
    bool           bDrawDebug,
    float          DebugDrawTime)
{
    FDescendAttemptResult Out;


    if (!WorldContext)
    {
        return Out;
    }
    
    const UWorld* World = WorldContext->GetWorld();
    if (!World)
    {
        return Out;
    }

    const FVector UpDirectionNormalize  = UpDirection.GetSafeNormal();
    const FVector ForwardDirectionNormalized = ForwardDirection.GetSafeNormal();
    if (UpDirectionNormalize.IsNearlyZero() || ForwardDirectionNormalized.IsNearlyZero())
    {
        return Out;
    }
    
    const float FullHeight = CapsuleHalfHeight * 2.f;
    
    // --- Phase 1: march ACROSS the top at head height, probe DOWN ---
    // Standing on the surface: march forward at head height, probe straight
    // down through the body height. hit->miss = the far edge to descend off.
    FLedgeDetectionQuery Query;
    Query.MarchStart          = FeetLocation + UpDirectionNormalize * FullHeight; // Starting at the head
    Query.MarchDirection      = ForwardDirectionNormalized;
    Query.MarchDistance       = Config.MaxLedgeDistance;
    Query.ProbeDirection      = - UpDirectionNormalize;
    Query.ProbeDistance       = FullHeight + Config.MaxDropProbe; // compensate capsule height
    Query.StepCount           = Config.StepCount;
    Query.ContinuityTolerance = Config.ContinuityTolerance;

    
    const FLedgeDetectionResult BackLedge = FindLedge(WorldContext, Query, Channel, IgnoreActors, bDrawDebug, DebugDrawTime);

    if (!BackLedge.bFound)
    {

        if (bDrawDebug)
        {
            GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Descend: No Ledge"));
        }
        
        return Out; // No Ledge - probably too Thick. or too Thin for ledge detection
    }
    
    // --- Phase 2: clearance sweep from character center toward the back edge ---
    // Expect CLEAR (miss = far side has room for the body to pass over).
    const FVector ClearStart = FeetLocation + UpDirectionNormalize * CapsuleHalfHeight;                        // capsule center at start location corrected with feets
    const FVector ClearEnd   = BackLedge.CornerLocation + UpDirectionNormalize * CapsuleHalfHeight;             // toward the edge corner
    
    
    FCollisionQueryParams SweepParams(SCENE_QUERY_STAT(FindDescend), false);
    SweepParams.AddIgnoredActors(IgnoreActors);
    SweepParams.AddIgnoredActors(SweepIgnoreActors);

    const FCollisionShape Capsule = FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight);
    FHitResult ClearanceSweepHit;
    const bool bBlocked = World->SweepSingleByChannel(ClearanceSweepHit, ClearStart, ClearEnd, FQuat::Identity, Channel, Capsule, SweepParams);

    if (bDrawDebug)
    {


        DrawDebugLine(World, ClearStart, ClearEnd,bBlocked ? FColor::Red : FColor::Green, false, DebugDrawTime, 0, 1.f);

        FColor DebugCapsuleColor = bBlocked ? FColor::Red : FColor::Green;
        FVector DebugCapsuleLocation = bBlocked ? ClearanceSweepHit.Location : ClearEnd ;
        DrawDebugCapsule(World, DebugCapsuleLocation, CapsuleHalfHeight, CapsuleRadius,FQuat::Identity, DebugCapsuleColor, false, DebugDrawTime);
    }

    if (bBlocked)
    {

        if (bDrawDebug)
        {
            GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Descend: Sweep Obstruction"));
        }
        
        return Out; // anything in the pass-over path -> reject
    }

    // Success — back edge found, pass-over clear.
    Out.bValid    = true;
    Out.DescendLedgeResult = BackLedge;
    Out.FeetToLedgeDistance     = (BackLedge.CornerLocation - FeetLocation) | ForwardDirectionNormalized;
    return Out;
}

bool UTraversalStatics::TestMantleAttempt(
    const UObject* WorldContext,
    const FVector& FeetLocation,
    const FVector& UpDirection,
    const FVector& ForwardDirection,
    float          CapsuleRadius,
    float          CapsuleHalfHeight,
    const FAscendAttemptParams& AscendParams,
    ECollisionChannel Channel,
    const TArray<AActor*>& IgnoreActors,
    FMantleAttemptResult& OutResult,
    bool           bDrawDebug,
    float          DebugDrawTime)
{
    OutResult = FMantleAttemptResult{};

    if (!WorldContext)
    {
        return false;
    }
    
    const UWorld* World = WorldContext->GetWorld();
    if (!World)
    {
        return false;
    }

    const FVector Up  = UpDirection.GetSafeNormal();
    const FVector Fwd = ForwardDirection.GetSafeNormal();
    if (Up.IsNearlyZero() || Fwd.IsNearlyZero())
    {
        return false;
    }

    // ============================================================
    // ASCEND — approach sweep + front ledge (height band enforced
    // by the ascend march; no separate height gate needed).
    // ============================================================
    const FAscendAttemptResult Ascend = FindAscendData(WorldContext, FeetLocation, Up, Fwd,CapsuleRadius, CapsuleHalfHeight,AscendParams, Channel, IgnoreActors, bDrawDebug, DebugDrawTime);
    if (!Ascend.bValid)
    {
        return false;
    }

    // --- Metadata gate: obstacle must allow mantle ---
    {
        const AActor* WallActor = Ascend.ApproachHit.GetActor();
        const UTraversalTargetComponent* TraversalComponent = WallActor ? WallActor->FindComponentByClass<UTraversalTargetComponent>() : nullptr;
        if (!TraversalComponent || !TraversalComponent->bAllowMantle)
        {
            return false;
        }
    }

    // ============================================================
    // STAND SWEEP — capsule DOWN onto the top at the lip, settle
    // on the surface + confirm fit (mantle terminal).
    // ============================================================
    const float HalfHeight = CapsuleHalfHeight;
    const FCollisionShape Capsule = FCollisionShape::MakeCapsule(CapsuleRadius, HalfHeight);

    FCollisionQueryParams Params(SCENE_QUERY_STAT(MantleStand), false);
    Params.AddIgnoredActors(IgnoreActors);

    const float Margin =  1.f; //Ascend.FrontLedge.Precision + 1.f;
    const FVector StandStart = Ascend.FrontLedge.CornerLocation + Up * (HalfHeight + Margin);
    const FVector StandEnd   = StandStart - Up * Margin;

    FHitResult ClearanceCheckHit;
    const bool HasTop = World->SweepSingleByChannel(ClearanceCheckHit, StandStart, StandEnd, FQuat::Identity, Channel, Capsule, Params);

    // TODO check for actual test actor , there might be any other obtruction
  
    if (bDrawDebug)
    {
        bool bClearanceCheckSuccess = !ClearanceCheckHit.bStartPenetrating && HasTop;
        DrawDebugLine(World, StandStart, StandEnd,bClearanceCheckSuccess ? FColor::Green : FColor::Red, false, DebugDrawTime, 0, 1.f);

        FColor DebugCapsuleColor = bClearanceCheckSuccess ? FColor::Green : FColor::Red;
        FVector DebugCapsuleLocation = bClearanceCheckSuccess ? ClearanceCheckHit.Location : StandStart ;
        DrawDebugCapsule(World, DebugCapsuleLocation, CapsuleHalfHeight, CapsuleRadius,FQuat::Identity, DebugCapsuleColor, false, DebugDrawTime);
        
    }

    // penetration means, no space
    if (ClearanceCheckHit.bStartPenetrating)
    {
        return false; // no headroom on top
    }
    if (!HasTop)
    {
        return false; // no surface to stand on
    }

    // ============================================================
    // Success — both targets as FEET positions.
    // ============================================================
    OutResult.bValid           = true;
    OutResult.ApproachFeetLocation = Ascend.ApproachFeet;   // target 1: feet at wall base
    OutResult.ClimbedFeetLocation    = ClearanceCheckHit.ImpactPoint;    // target 2: feet on top

    if (bDrawDebug)
    {
        DrawDebugSphere(World, OutResult.ApproachFeetLocation, 6.f, 10, FColor::Cyan,   false, DebugDrawTime);
        DrawDebugSphere(World, OutResult.ClimbedFeetLocation,    6.f, 10, FColor::Yellow, false, DebugDrawTime);
    }

    return true;
}

bool UTraversalStatics::TestVaultAttempt(
    const UObject* WorldContext,
    const FVector& FeetLocation,
    const FVector& UpDirection,
    const FVector& ForwardDirection,
    float          CapsuleRadius,
    float          CapsuleHalfHeight,
    const FAscendAttemptParams& AscendParams,
    const FDescendAttemptParams& DescendParams,
    float          LandingSweepDistance,
    ECollisionChannel Channel,
    const TArray<AActor*>& IgnoreActors,
    FVaultAttemptResult& OutResult,
    bool           bDrawDebug,
    float          DebugDrawTime)
{
    OutResult = FVaultAttemptResult{};

    if (!WorldContext)
    {
        return false;
    }
    
    const UWorld* World = WorldContext->GetWorld();
    if (!World)
    {
        return false;
    }

    const FVector TraversalUp  = UpDirection.GetSafeNormal();
    const FVector TraversalForward = ForwardDirection.GetSafeNormal();
    if (TraversalUp.IsNearlyZero() || TraversalForward.IsNearlyZero())
    {
        if (bDrawDebug)
        {
            GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Vault :Invalid Directions"));
        }
        
        return false;
    }

    const float HalfHeight = CapsuleHalfHeight;
    const FCollisionShape Capsule = FCollisionShape::MakeCapsule(CapsuleRadius, HalfHeight);

    // ============================================================
    // ASCEND — approach sweep + front ledge (height band enforced
    // by the ascend march).
    // ============================================================
    const FAscendAttemptResult Ascend = FindAscendData(WorldContext, FeetLocation, TraversalUp, TraversalForward,CapsuleRadius, HalfHeight, AscendParams, Channel, IgnoreActors, bDrawDebug, DebugDrawTime);

    if (!Ascend.bValid)
    {
        if (bDrawDebug)
        {
            GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Vault: Invalid Ascend Data"));
        }
        
        return false;
    }

    // --- Metadata gate: obstacle must allow vault ---

    AActor* WallActor = Ascend.ApproachHit.GetActor();
    const UTraversalTargetComponent* TraversalTargetComp = WallActor ? WallActor->FindComponentByClass<UTraversalTargetComponent>() : nullptr;
    if (!TraversalTargetComp || !TraversalTargetComp->bAllowVault)
    {

        if (bDrawDebug)
        {
            GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Traversal Target No Valid"));
        }
        
        return false;
    }
    

    // ============================================================
    // DESCEND — back ledge + clearance. Starts from the front lip
    // (passed as the descend feet reference).
    // ============================================================

    // make sure potential surface does not block sweeping for clearance , we expect edge detection march is enoght for now
    // Other fall back is to simply march with capsule along the surface , but we spare this overkill for now
    TArray<AActor*> DescentSweepIgnoreActors;;
    DescentSweepIgnoreActors.Add(WallActor);


    auto DescentStartLocation = Ascend.FrontLedge.CornerLocation + TraversalForward * 5.f; // little  offset foirward  so we make sure we dont miss first trace //TODO actual correction for the angle
    
    const FDescendAttemptResult Descend = FindDescendData(WorldContext, DescentStartLocation, TraversalUp, TraversalForward,CapsuleRadius, HalfHeight,DescendParams, Channel, IgnoreActors, DescentSweepIgnoreActors, bDrawDebug, DebugDrawTime);

    if (!Descend.bValid)
    {

        if (bDrawDebug)
        {
            GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Invalid Descend Data"));
        }
        
        return false; // too thick, or pass-over blocked
    }

    // ============================================================
    // LANDING SWEEP — capsule DOWN past the back edge (vault terminal).
    // Inverted: miss = open drop (valid), late hit = floor, early hit = obstruction.
    // ============================================================
    FCollisionQueryParams LandParams(SCENE_QUERY_STAT(VaultLanding), false);
    LandParams.AddIgnoredActors(IgnoreActors);
    if (const AActor* VaultActor = Descend.DescendLedgeResult.FrontFaceHit.GetActor())
    {
        LandParams.AddIgnoredActor(VaultActor);
    }


     auto LandingOffsetDirection = Descend.DescendLedgeResult.SurfaceHitNormal;
    
    const float Margin = 5.f;//Descend.BackLedge.Precision + 1.f;
    const FVector LandingSweepStart =   Descend.DescendLedgeResult.CornerLocation + LandingOffsetDirection * (CapsuleRadius + Margin) +  TraversalUp * (HalfHeight + Margin); // we try to exit rotation - along the ledge normal 
    const FVector LandingSweepEnd   =     LandingSweepStart - TraversalUp * LandingSweepDistance;

    FHitResult LandingSweep;
    const bool bLandSweepHit = World->SweepSingleByChannel(LandingSweep, LandingSweepStart, LandingSweepEnd, FQuat::Identity, Channel, Capsule, LandParams);

    if (bDrawDebug)
    {
        DrawDebugLine(World, LandingSweepStart, LandingSweepEnd, !bLandSweepHit ? FColor::Green : FColor::Red, false, DebugDrawTime, 0, 1.f);
        FColor LandSweepColor = !LandingSweep.bStartPenetrating ? FColor::Green : FColor::Red;
        DrawDebugCapsule(World, bLandSweepHit ? LandingSweep.Location : LandingSweepEnd, HalfHeight, CapsuleRadius, FQuat::Identity,LandSweepColor,false, DebugDrawTime);
    }

    if (LandingSweep.bStartPenetrating)
    {
        return false; // obstruction at descent start -> won't fit
    }

    if (bLandSweepHit)
    {
        // const float DropFromBack = (Descend.DescendLedgeResult.CornerLocation - LandingSweep.Location) | TraversalUp;
        // if (DropFromBack < HalfHeight) // WIP Do we need this here ?
        // {
        //     if (bDrawDebug)
        //     {
        //         GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, TEXT("Vault : Invalid , Landing height too small"));
        //     }
        //
        //     return false; // hit too high -> obstruction, not a landing
        // }
        
        OutResult.bHasLanding     = true;
        OutResult.LandingFeetLocation = LandingSweep.Location - HalfHeight * -TraversalUp;
    }
    else
    {
        OutResult.bHasLanding = false; // open drop beyond range -> still valid
    }

    // ============================================================
    // Success — 3 warp targets + landing data (feet positions).
    // ============================================================
    OutResult.bValid             = true;
    OutResult.ApproachLocation   = Ascend.ApproachFeet;
    OutResult.FrontLedgeLocation = Ascend.FrontLedge.CornerLocation;
    OutResult.BackLedgeLocation  = Descend.DescendLedgeResult.CornerLocation;
    
    return true;
}
