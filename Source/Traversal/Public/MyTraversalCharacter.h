// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Traversal/TraversalCharacter.h"
#include "MyTraversalCharacter.generated.h"

UCLASS()
class TRAVERSAL_API AMyTraversalCharacter : public ATraversalCharacter
{
	GENERATED_BODY()


public:
	// Sets default values for this character's properties
	AMyTraversalCharacter();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void PossessedBy(AController* NewController) override;

	virtual void UnPossessed() override; 

	// In your character header (.h), inside the class:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UMotionWarpingComponent> MotionWarpingComponent;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UMotionWarpingComponent* GetMotionWarpingComponent();
};
