// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TraversalStatics.h"

#include "Abilities/GameplayAbility.h"

#include "GameplayAbility_Mantling.generated.h"

/**
 * 
 */
UCLASS(Abstract)
class TRAVERSAL_API UGameplayAbility_Mantling : public UGameplayAbility
{
	GENERATED_BODY()

	UGameplayAbility_Mantling();
	
	virtual void ActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
	// EditDefaultsOnly config
	UPROPERTY(EditDefaultsOnly, Category = "Mantle")
	FAscendAttemptParams AscendParams;

	UPROPERTY(EditDefaultsOnly, Category = "Mantle")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UPROPERTY(EditDefaultsOnly, Category = "Mantle|Warp")
	FName ApproachWarpTargetName = "MantleApproach";

	UPROPERTY(EditDefaultsOnly, Category = "Mantle|Warp")
	FName ClimbWarpTargetName = "MantleClimb";

	UPROPERTY(EditDefaultsOnly, Category = "Mantle|Debug")
	bool bDrawDebug = false;

	UPROPERTY(EditDefaultsOnly, Category = "Mantle|Debug")
	float DebugDrawTime = 2.f;

	// montage selection — simplest: a sorted list or a couple of ranges
	UPROPERTY(EditDefaultsOnly, Category = "Mantle|Anim")
	TObjectPtr<UAnimMontage> LowMantleMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Mantle|Anim")
	TObjectPtr<UAnimMontage> HighMantleMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Mantle|Anim")
	float LowToHighMantleThreshold = 125;

	UFUNCTION()
	void OnMontageFinished();
	
	virtual void EndAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	UAnimMontage* SelectMontage(float Height) const;
};
