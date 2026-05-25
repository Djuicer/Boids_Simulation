// Fill out your copyright notice in the Description page of Project Settings.


#include "Spawner.h"

// Sets default values
ASpawner::ASpawner()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ASpawner::BeginPlay()
{
	Super::BeginPlay();

	for(int i = 0; i < MaxHarvesterShipCount; i++)
	{
		SpawnHarvesterShip();
	}

	for(int i = 0; i < MaxAsteroidCount; i++)
	{
		FVector SpawnLocation(FMath::RandRange(0.0f, 5000.0f),FMath::RandRange(-2500.0f, 2500.0f),FMath::RandRange(-2500.0f, 2500.0f));
		if(AsteroidClusterClass)
		{
			AsteroidClusters.Add(Cast<AAsteroidCluster>(GetWorld()->SpawnActor(AsteroidClusterClass, &SpawnLocation)));
		}
	}
	
}

void ASpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if(NumHarvesterShips < MaxHarvesterShipCount * 0.2f)
	{
		while(NumHarvesterShips < MaxHarvesterShipCount)
		{
			SpawnHarvesterShip();
		}
	}
}

void ASpawner::SpawnHarvesterShip()
{
	FVector SpawnLocation(FMath::RandRange(500.0f, 4500.0f),FMath::RandRange(-2000.0f, 2000.0f),FMath::RandRange(-2000.0f, 2000.0f));
	if(HarvesterShipClass)
	{
		ABoid* SpawnedShip = Cast<ABoid>(GetWorld()->SpawnActor(HarvesterShipClass, &SpawnLocation,&FRotator::ZeroRotator));
		if(SpawnedShip)
		{
			SpawnedShip->Spawner = this;
			SetShipVariables(SpawnedShip);
			NumHarvesterShips++;
		}
	}
}

void ASpawner::SetShipVariables(ABoid* Ship)
{
	
}

