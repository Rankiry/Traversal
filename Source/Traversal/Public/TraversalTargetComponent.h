// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TraversalTargetComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class TRAVERSAL_API UTraversalTargetComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UTraversalTargetComponent();

	
	UPROPERTY(EditAnywhere, Category="Traversal")
	bool bAllowVault = true;

	UPROPERTY(EditAnywhere, Category="Traversal")
	bool bAllowMantle = true;
	
	//UPROPERTY(EditAnywhere, Category="Traversal")
	//TObjectPtr<UTraversalAnimSet> AnimSetOverride = nullptr;
	
};
