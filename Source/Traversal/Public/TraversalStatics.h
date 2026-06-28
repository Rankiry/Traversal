// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "Kismet/BlueprintFunctionLibrary.h"
#include "TraversalStatics.generated.h"


class UTraversalTargetComponent;

// Descend INPUTS
USTRUCT(BlueprintType)
struct FDescendAttemptParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxLedgeDistance = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxDropProbe = 100.f; // how far below the surface to probe (catches the edge)

	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 StepCount = 12;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ContinuityTolerance = 4.f;

};

USTRUCT(BlueprintType)
struct FLedgeDetectionResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) bool    bFound = false;
	UPROPERTY(BlueprintReadOnly) FVector CornerLocation = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly) FVector SurfaceHitNormal = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly) FVector FaceHitNormal = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly) FHitResult FrontFaceHit;
	UPROPERTY(BlueprintReadOnly) FHitResult TopSurfaceHit;
};

USTRUCT(BlueprintType)
struct FLedgeDetectionQuery
{
	GENERATED_BODY()

	// Geometry of the march.
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector MarchStart = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector MarchDirection = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float   MarchDistance = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector ProbeDirection = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float   ProbeDistance = 0.f;

	// // March tunables.
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 StepCount = 12;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ContinuityTolerance = 4.f;
	// UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 RefineStepCount = 5;
	// UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 RefineIterations = 1;

	// offset along the probe direction to fire a confirmation trace to probe the top surface (too thin - object can fail if large , to small)
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ConfirmationTraceOffset = 5.f;
	
};


USTRUCT(BlueprintType)
struct FAscendAttemptResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) bool         bValid = false;
	UPROPERTY(BlueprintReadOnly) FVector      ApproachFeet = FVector::ZeroVector; // feet at wall base
	UPROPERTY(BlueprintReadOnly) FLedgeDetectionResult FrontLedge;                          // climbed edge (location/normal/precision)
	UPROPERTY(BlueprintReadOnly) FHitResult   ApproachHit;                             // for metadata + normal
};

// Ascend INPUTS
USTRUCT(BlueprintType)
struct FAscendAttemptParams
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ApproachReach = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MinHeight = 50.f;   
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxHeight = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxApproachAngle = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 StepCount = 12;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ContinuityTolerance = 4.f;

};
USTRUCT(BlueprintType)
struct FDescendAttemptResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) bool         bValid = false;
	UPROPERTY(BlueprintReadOnly) FLedgeDetectionResult DescendLedgeResult;   // far top edge (exit point)
	UPROPERTY(BlueprintReadOnly) float         FeetToLedgeDistance = 0.f; // start -> back edge
};



USTRUCT(BlueprintType)
struct FMantleAttemptResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) bool    bValid = false;
	UPROPERTY(BlueprintReadOnly) FVector ApproachFeetLocation = FVector::ZeroVector; // feet at wall base
	UPROPERTY(BlueprintReadOnly) FVector ClimbedFeetLocation = FVector::ZeroVector;    // feet on top
};

USTRUCT(BlueprintType)
struct FVaultAttemptResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) bool    bValid = false;

	// Warp targets (feet positions).
	UPROPERTY(BlueprintReadOnly) FVector ApproachLocation = FVector::ZeroVector;   // wall base
	UPROPERTY(BlueprintReadOnly) FVector FrontLedgeLocation = FVector::ZeroVector; // near top (plant)
	UPROPERTY(BlueprintReadOnly) FVector BackLedgeLocation = FVector::ZeroVector;  // far top (clear)

	// Landing — validated by the sweep, carried as data.
	UPROPERTY(BlueprintReadOnly) bool    bHasLanding = false;
	UPROPERTY(BlueprintReadOnly) FVector LandingFeetLocation = FVector::ZeroVector;
};

/**
 * 
 */
UCLASS()
class TRAVERSAL_API UTraversalStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	

	UFUNCTION(BlueprintCallable, Category = "Traversal")
	static FLedgeDetectionResult FindLedge(
		const UObject* WorldContext,
		const FLedgeDetectionQuery& Query,
		ECollisionChannel Channel,
		const TArray<AActor*>& IgnoreActors,
		bool           bDrawDebug = false,
		float          DebugDrawTime = 2.f);
	
	UFUNCTION(BlueprintCallable, Category = "Traversal")
	static FAscendAttemptResult FindAscendData(
		const UObject* WorldContext,
		const FVector& FeetLocation,
		const FVector& UpDirection,
		const FVector& ForwardDirection,
		float          CapsuleRadius,
		float          CapsuleHalfHeight,
		const FAscendAttemptParams& Config,
		ECollisionChannel Channel,
		const TArray<AActor*>& IgnoreActors,
		bool           bDrawDebug = false,
		float          DebugDrawTime = 2.f);

	UFUNCTION(BlueprintCallable, Category = "Traversal")
	static FDescendAttemptResult FindDescendData(
		const UObject* WorldContext,
		const FVector& FeetLocation,
		const FVector& UpDirection,
		const FVector& ForwardDirection,
		float CapsuleRadius,
		float CapsuleHalfHeight,
		const FDescendAttemptParams& Config,
		ECollisionChannel Channel,
		const TArray<AActor*>& IgnoreActors,
		const TArray<AActor*>& SweepIgnoreActors, bool bDrawDebug = false, float DebugDrawTime = 2.f);
	
	UFUNCTION(BlueprintCallable, Category = "Traversal")
	static bool TestMantleAttempt(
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
		bool           bDrawDebug = false,
		float          DebugDrawTime = 2.f);

	UFUNCTION(BlueprintCallable, Category = "Traversal")
	static bool TestVaultAttempt(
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
	bool           bDrawDebug = false,
	float          DebugDrawTime = 2.f);
};
