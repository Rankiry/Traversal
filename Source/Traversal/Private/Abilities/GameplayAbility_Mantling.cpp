// Fill out your copyright notice in the Description page of Project Settings.


#include "Abilities/GameplayAbility_Mantling.h"

#include "MotionWarpingComponent.h"
#include "MyTraversalCharacter.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"


UGameplayAbility_Mantling::UGameplayAbility_Mantling()
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UGameplayAbility_Mantling::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    if (!HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
    {
        return;
    }

    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    AMyTraversalCharacter* Character = Cast<AMyTraversalCharacter>(ActorInfo->AvatarActor.Get());
    if (!Character)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
    UMotionWarpingComponent* Warp = Character->GetMotionWarpingComponent();
    if (!Capsule || !Warp)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    // --- Build probe inputs from the character ---
    const FVector Feet    = Character->GetActorLocation() - FVector(0, 0, Capsule->GetScaledCapsuleHalfHeight());
    const FVector Up      = Character->GetActorUpVector();
    const FVector Forward = Character->GetActorForwardVector();

    TArray<AActor*> IgnoreActors;
    IgnoreActors.Add(Character);

    // --- Run the mantle probe ---
    FMantleAttemptResult Mantle;
    const bool bValid = UTraversalStatics::TestMantleAttempt(
        Character,
        Feet, Up, Forward,
        Capsule->GetScaledCapsuleRadius(),
        Capsule->GetScaledCapsuleHalfHeight(),
        AscendParams,                // EditDefaultsOnly on this ability
        TraceChannel,                // EditDefaultsOnly
        IgnoreActors,
        Mantle,
        bDrawDebug, DebugDrawTime);

    if (!bValid)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true); // nothing to mantle -> nothing happens
        return;
    }
	
    // --- Pick the montage (by height, from your anim set) ---
    const float MantleHeight = (Mantle.ClimbedFeetLocation - Feet) | Up;
    UAnimMontage* Montage = SelectMontage(MantleHeight);
    if (!Montage)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    // --- Push Motion Warping targets ---
    const FRotator Facing = Character->GetActorRotation(); // approach facing (gated by angle, no correction)

    Warp->AddOrUpdateWarpTargetFromLocationAndRotation(ApproachWarpTargetName, Mantle.ApproachFeetLocation, Facing);
    Warp->AddOrUpdateWarpTargetFromLocationAndRotation(ClimbWarpTargetName, Mantle.ClimbedFeetLocation, Facing);

    // --- Switch movement mode so root motion Z is respected ---
    if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
    {
        Move->SetMovementMode(MOVE_Flying);
    }

    // --- Play montage and wait ---
    UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, Montage);

    Task->OnCompleted.AddDynamic(this, &UGameplayAbility_Mantling::OnMontageFinished);
    Task->OnInterrupted.AddDynamic(this, &UGameplayAbility_Mantling::OnMontageFinished);
    Task->OnCancelled.AddDynamic(this, &UGameplayAbility_Mantling::OnMontageFinished);
    Task->OnBlendOut.AddDynamic(this, &UGameplayAbility_Mantling::OnMontageFinished);
    Task->ReadyForActivation();
}

void UGameplayAbility_Mantling::OnMontageFinished()
{
	if (AMyTraversalCharacter* Character = Cast<AMyTraversalCharacter>(GetAvatarActorFromActorInfo()))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			Move->SetMovementMode(MOVE_Walking);
		}
	}
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

UAnimMontage* UGameplayAbility_Mantling::SelectMontage(float Height) const
{
	return (Height >= LowToHighMantleThreshold) ? HighMantleMontage : LowMantleMontage;
}

void UGameplayAbility_Mantling::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ActorInfo)
	{
		if (AMyTraversalCharacter* Character = Cast<AMyTraversalCharacter>(ActorInfo->AvatarActor.Get()))
		{
			if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
			{
				if (Move->MovementMode == MOVE_Flying)
				{
					Move->SetMovementMode(MOVE_Walking);
				}
			}
		}
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

