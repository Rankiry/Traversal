// Fill out your copyright notice in the Description page of Project Settings.


#include "MyTraversalCharacter.h"

#include "AbilitySystemComponent.h"
#include "MotionWarpingComponent.h"

// Sets default values
AMyTraversalCharacter::AMyTraversalCharacter()
{
	
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// In your character constructor (.cpp):
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarpingComponent"));
	
}

// Called when the game starts or when spawned
void AMyTraversalCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this,this);
	}
}

void AMyTraversalCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->RefreshAbilityActorInfo(); // player controller refresh
	}
}

void AMyTraversalCharacter::UnPossessed()
{
	Super::UnPossessed();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->RefreshAbilityActorInfo(); // player controller refresh
	}
}

// Called every frame
void AMyTraversalCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// Called to bind functionality to input
void AMyTraversalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

UMotionWarpingComponent* AMyTraversalCharacter::GetMotionWarpingComponent()
{
	return MotionWarpingComponent;
}

