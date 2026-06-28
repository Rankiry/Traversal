// Fill out your copyright notice in the Description page of Project Settings.


#include "Abilities/GameplayAbility_Vaulting.h"

#include "MotionWarpingComponent.h"
#include "MyTraversalCharacter.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

// This is here as temp hack , for outer loop to know that we cant vault. , !we not caching, because we dont care
bool UGameplayAbility_Vaulting::CanActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayTagContainer* SourceTags,
    const FGameplayTagContainer* TargetTags,
    OUT FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
    {
        return false;
    }

    const AMyTraversalCharacter* Character = Cast<AMyTraversalCharacter>(ActorInfo->AvatarActor.Get());
    if (!Character) return false;

    UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
    if (!Capsule) return false;

    const FVector Feet    = Character->GetActorLocation() - FVector(0, 0, Capsule->GetScaledCapsuleHalfHeight());
    const FVector Up      = Character->GetActorUpVector();
    const FVector Forward = Character->GetActorForwardVector();

    TArray<AActor*> IgnoreActors;
    IgnoreActors.Add(const_cast<AActor*>(static_cast<const AActor*>(Character)));

    FVaultAttemptResult Vault;
    return UTraversalStatics::TestVaultAttempt(
        Character, Feet, Up, Forward,
        Capsule->GetScaledCapsuleRadius(),
        Capsule->GetScaledCapsuleHalfHeight(),
        AscendParams, DescendParams, MaxLandingDrop,
        TraceChannel, IgnoreActors, Vault,
        false, 0.f); // no debug in the can-check
}



void UGameplayAbility_Vaulting::ActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData)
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

    UCapsuleComponent* CapsuleComp = Character->GetCapsuleComponent();
    UMotionWarpingComponent* MotionWarpComp = Character->GetMotionWarpingComponent();
    if (!CapsuleComp || !MotionWarpComp)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    // --- Build probe inputs ---
    const FVector Feet    = Character->GetActorLocation() - FVector(0, 0, CapsuleComp->GetScaledCapsuleHalfHeight());
    const FVector Up      = Character->GetActorUpVector();
    const FVector Forward = Character->GetActorForwardVector();

    TArray<AActor*> IgnoreActors;
    IgnoreActors.Add(Character);

    // --- Run the vault probe ---
    FVaultAttemptResult Vault;
    const bool bValid = UTraversalStatics::TestVaultAttempt(
        Character,
        Feet, Up, Forward,
        CapsuleComp->GetScaledCapsuleRadius(),
        CapsuleComp->GetScaledCapsuleHalfHeight(),
        AscendParams,
        DescendParams,
        MaxLandingDrop,
        TraceChannel,
        IgnoreActors,
        Vault,
        bDrawDebug, DebugDrawTime);

    if (!bValid)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    // --- Pick the montage by  SPEED ---
    const float Speed = Character->GetVelocity().Size2D();
    UAnimMontage* Montage = SelectMontage(Speed);
    if (!Montage)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    // --- Push the three Motion Warping targets ---
    const FRotator Facing = Character->GetActorRotation();

    MotionWarpComp->AddOrUpdateWarpTargetFromLocationAndRotation(ApproachWarpTargetName,  Vault.ApproachLocation,   Facing);
    MotionWarpComp->AddOrUpdateWarpTargetFromLocationAndRotation(FrontLedgeWarpTargetName, Vault.FrontLedgeLocation, Facing);
    MotionWarpComp->AddOrUpdateWarpTargetFromLocationAndRotation(BackLedgeWarpTargetName,  Vault.BackLedgeLocation,  Facing);

    // --- Flying so root motion Z is respected ---
    if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
    {
        Move->SetMovementMode(MOVE_Flying);
    }

    
    // --- Play montage and wait ---
    UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, Montage);
    Task->OnCompleted.AddDynamic(this, &UGameplayAbility_Vaulting::OnMontageFinished);
    Task->OnInterrupted.AddDynamic(this, &UGameplayAbility_Vaulting::OnMontageFinished);
    Task->OnCancelled.AddDynamic(this, &UGameplayAbility_Vaulting::OnMontageFinished);
    Task->OnBlendOut.AddDynamic(this, &UGameplayAbility_Vaulting::OnMontageFinished);
    Task->ReadyForActivation();
}

void UGameplayAbility_Vaulting::OnMontageFinished()
{
    EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGameplayAbility_Vaulting::EndAbility(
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
                    Move->SetMovementMode(MOVE_Falling);
                }
            }
        }
    }
    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UAnimMontage* UGameplayAbility_Vaulting::SelectMontage(float Speed) const
{
    return (Speed >= RunVaultSpeedThreshold) ? RunVaultMontage : SlowVaultMontage;
}