// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TraversalStatics.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayAbility_Vaulting.generated.h"

/**
 * 
 */
UCLASS(Abstract)
class TRAVERSAL_API UGameplayAbility_Vaulting : public UGameplayAbility
{
	GENERATED_BODY()


	UPROPERTY(EditDefaultsOnly, Category = "Vault")
	FAscendAttemptParams AscendParams;

	UPROPERTY(EditDefaultsOnly, Category = "Vault")
	FDescendAttemptParams DescendParams;

	UPROPERTY(EditDefaultsOnly, Category = "Vault")
	float MaxLandingDrop = 200.f;

	UPROPERTY(EditDefaultsOnly, Category = "Vault")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	// Warp names — must match the montage notify windows.
	UPROPERTY(EditDefaultsOnly, Category = "Vault|Warp")
	FName ApproachWarpTargetName = "VaultApproach";
	
	UPROPERTY(EditDefaultsOnly, Category = "Vault|Warp")
	FName FrontLedgeWarpTargetName = "VaultClimb";
	
	UPROPERTY(EditDefaultsOnly, Category = "Vault|Warp")
	FName BackLedgeWarpTargetName = "VaultHover";

	// Speed threshold: below = slow/standing vault, at/above = run vault.
	UPROPERTY(EditDefaultsOnly, Category = "Vault|Anim")
	float RunVaultSpeedThreshold = 100.f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Vault|Anim")
	TObjectPtr<UAnimMontage> SlowVaultMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Vault|Anim")
	TObjectPtr<UAnimMontage> RunVaultMontage;

	virtual bool CanActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	
	virtual void ActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
	UFUNCTION()
	void OnMontageFinished();
	
	UAnimMontage* SelectMontage(float Speed) const;
	
	UPROPERTY(EditDefaultsOnly, Category = "Vault|Debug")
	bool bDrawDebug = false;
	UPROPERTY(EditDefaultsOnly, Category = "Vault|Debug")
	float DebugDrawTime = 2.f;
	
};
