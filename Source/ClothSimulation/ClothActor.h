#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include "ClothActor.generated.h"

struct FClothSpring
{
    int32 A;
    int32 B;
    double RestLength;
};

UCLASS()
class CLOTHSIMULATION_API AClothActor : public AActor
{
    GENERATED_BODY()

public:
    AClothActor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cloth")
    TObjectPtr<UProceduralMeshComponent> ClothMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth")
    int32 Rows = 15;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth")
    int32 Columns = 15;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth")
    float Spacing = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth|Physics")
    float Stiffness = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth|Physics")
    float ParticleMass = 0.01f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth|Physics")
    float Damping = 0.05f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth|Physics")
    bool bPinCornersOnly = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth|Wind")
    bool bWindEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth|Wind")
    FVector WindVelocity = FVector(500.0, 0.0, 0.0);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth|Collision")
    TObjectPtr<AActor> CollisionSphere;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cloth|Collision")
    float SphereRadius = 50.0f;

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

private:
    // Local coordinates in cm, velocities in cm/s, forces in kg*cm/s^2.
    TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector> Normals;
    TArray<FClothSpring> Springs;
    TArray<FVector> Velocities;
    TArray<FVector> Forces;
    TArray<bool> Pinned;

    double TimeAccumulator = 0.0;

    void GenerateMesh();
    void InitializePhysics();
    void AddSpring(int32 A, int32 B);

    void CalculateForces();
    void ApplyWind();
    void Integrate(double DeltaTime);
    void ResolveSphereCollision();

    void CalculateNormals();
    void UpdateMesh();
};
