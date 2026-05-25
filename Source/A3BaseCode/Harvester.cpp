// Fill out your copyright notice in the Description page of Project Settings.


#include "Harvester.h"

#include "Spawner.h"
#include "Engine/StaticMeshActor.h"

FVector AHarvester::AvoidBoids(TArray<AActor*> Flock)
{
	// 1. Get a vector between it and our current boid
	// 2. Multiply by a factor
	// 3. Add this value to our steering vector
	// 4. Divide this by the number of boids in radius
	// 5. Normalise and calculate based on current velocity
	// 6. Multiple by the Strength value (how much of an impact)
	// 7. Return Steering
	
	FVector Steering = FVector::ZeroVector;
	int32 FlockCount = 0;

	for (AActor* OverlapActor : Flock)
	{
		AHarvester* OtherBoid = Cast<AHarvester>(OverlapActor);

		if (OtherBoid == nullptr || OtherBoid == this)
		{
			continue;
		}

		FVector Offset = this->GetActorLocation() - OtherBoid->GetActorLocation();
		float Distance = Offset.Size();

		FVector AvoidBoidDirection = Offset.GetSafeNormal();

		float ProximityFactor = 1.0f - (Distance / this->PerceptionSensor->GetScaledSphereRadius());
		ProximityFactor = FMath::Clamp(ProximityFactor, 0.0f, 1.0f);

		Steering += ProximityFactor * AvoidBoidDirection;
		FlockCount++;
	}

	if (FlockCount > 0)
	{
		Steering /= FlockCount;
		Steering = Steering.GetSafeNormal() - this->BoidVelocity.GetSafeNormal();
		Steering *= AvoidBoidsStrength;
		return Steering;
	}

	return FVector::ZeroVector;
}

FVector AHarvester::VelocityMatching(TArray<AActor*> Flock)
{
	FVector Steering = FVector::ZeroVector;
	int32 FlockCount = 0;

	for (AActor* OverlapActor : Flock)
	{
		AHarvester* OtherBoid = Cast<AHarvester>(OverlapActor);

		if (OtherBoid == nullptr || OtherBoid == this)
		{
			continue;
		}

		Steering += OtherBoid->BoidVelocity.GetSafeNormal();
		FlockCount++;
	}

	if (FlockCount > 0)
	{
		Steering /= FlockCount;
		Steering = Steering.GetSafeNormal() - this->BoidVelocity.GetSafeNormal();
		Steering *= VelocityMatchingStrength;
		return Steering;
	}

	return FVector::ZeroVector;
}

FVector AHarvester::FlockCentering(TArray<AActor*> Flock)
{
	FVector Steering = FVector::ZeroVector;
	FVector AveragePosition = FVector::ZeroVector;
	int32 FlockCount = 0;

	for (AActor* OverlapActor : Flock)
	{
		AHarvester* OtherBoid = Cast<AHarvester>(OverlapActor);

		if (OtherBoid == nullptr || OtherBoid == this)
		{
			continue;
		}

		AveragePosition += OtherBoid->GetActorLocation();
		FlockCount++;
	}

	if (FlockCount > 0)
	{
		AveragePosition /= FlockCount;

		Steering = AveragePosition - this->GetActorLocation();
		Steering = Steering.GetSafeNormal() - this->BoidVelocity.GetSafeNormal();
		Steering *= CenteringStrength;

		return Steering;
	}

	return FVector::ZeroVector;
}

FVector AHarvester::AvoidObstacle()
{
	if (AvoidanceSensors.Num() <= 0)
	{
		return FVector::ZeroVector;
	}

	FQuat SensorRotation = FQuat::FindBetweenVectors(
		AvoidanceSensors[0],
		this->GetActorForwardVector()
	);

	for (FVector AvoidanceSensor : AvoidanceSensors)
	{
		FVector NewSensorDirection = SensorRotation.RotateVector(AvoidanceSensor);

		FCollisionQueryParams TraceParameters;
		FHitResult Hit;

		GetWorld()->LineTraceSingleByChannel(
			Hit,
			this->GetActorLocation(),
			this->GetActorLocation() + NewSensorDirection * SensorRadius,
			ECC_GameTraceChannel1,
			TraceParameters
		);

		if (!Hit.bBlockingHit)
		{
			FVector Steering = NewSensorDirection.GetSafeNormal() - this->BoidVelocity.GetSafeNormal();
			Steering *= ObstacleAvoidanceStrength;
			return Steering;
		}
	}

	return FVector::ZeroVector;
}

FVector AHarvester::FlockTowardsTreasure(TArray<AActor*> NearbyActors)
{
	AAsteroidCluster* ClosestTreasure = nullptr;
	float ClosestDistanceSquared = BIG_NUMBER;

	for (AActor* OverlapActor : NearbyActors)
	{
		AAsteroidCluster* Treasure = Cast<AAsteroidCluster>(OverlapActor);

		if (Treasure == nullptr)
		{
			continue;
		}

		float DistanceSquared = FVector::DistSquared(
			this->GetActorLocation(),
			Treasure->GetActorLocation()
		);

		if (DistanceSquared < ClosestDistanceSquared)
		{
			ClosestDistanceSquared = DistanceSquared;
			ClosestTreasure = Treasure;
		}
	}

	if (ClosestTreasure)
	{
		FVector DesiredDirection =
			ClosestTreasure->GetActorLocation() - this->GetActorLocation();

		DesiredDirection = DesiredDirection.GetSafeNormal();

		FVector Steering =
			DesiredDirection - this->BoidVelocity.GetSafeNormal();

		Steering *= AsteroidStrength;

		return Steering;
	}

	return FVector::ZeroVector;
}


// Check collisions with other objects, specifically for Asteroids (point gathering) and Walls (death)
void AHarvester::OnHitboxOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                      UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if(Invincibility < 0)
	{
		if(OtherActor && OtherActor != this && OverlappedComponent->GetName().Equals(TEXT("Boid Collision Component")))
		{
			AAsteroidCluster* Asteroids = Cast<AAsteroidCluster>(OtherActor);
			if(Asteroids)
			{
				CollisionAsteroids = Asteroids;
				return;
			}

			AStaticMeshActor* Wall = Cast<AStaticMeshActor>(OtherActor);
			if(Wall)
			{
				Spawner->NumHarvesterShips--;
				Destroy();
				return;
			}
		}
	}
}

// If we leave an asteroid field update so that we know not to try and extract resources
void AHarvester::OnHitboxOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex)
{
	AAsteroidCluster* Asteroids = Cast<AAsteroidCluster>(OtherActor);
	if(Asteroids)
	{
		CollisionAsteroids = nullptr;
	}
}
