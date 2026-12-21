#include "ClothActor.h"
#include "Engine/World.h"

namespace
{
    constexpr double PhysicsStep = 1.0 / 240.0;
    constexpr double MaxFrameTime = 0.1;
    constexpr double GravityZ = -981.0; // cm/s^2
    constexpr double AirDensity = 1.225e-6; // kg/cm^3
    constexpr double DragCoefficient = 1.2;
    constexpr double GustSpatialScale = 0.015;
    constexpr double GustTimeScale = 1.5;
    constexpr double GustAmplitude = 0.8;
}

AClothActor::AClothActor()
{
    PrimaryActorTick.bCanEverTick = true;

    ClothMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ClothMesh"));

    SetRootComponent(ClothMesh);
}

void AClothActor::BeginPlay()
{
    Super::BeginPlay();

    if (Rows < 2 || Columns < 2 || Spacing <= 0.0f)
    {
        UE_LOG(LogTemp, Warning, TEXT("Cloth needs at least 2x2 points and positive spacing."));
        SetActorTickEnabled(false);
        return;
    }

    GenerateMesh();
    InitializePhysics();
}

void AClothActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (Vertices.IsEmpty() || ParticleMass <= 0.0f)
        return;

    TimeAccumulator += FMath::Min(static_cast<double>(DeltaTime), MaxFrameTime);

    if (TimeAccumulator < PhysicsStep)
        return;

    while (TimeAccumulator >= PhysicsStep)
    {
        CalculateForces();

        if (bWindEnabled)
            ApplyWind();

        Integrate(PhysicsStep);

        ResolveSphereCollision();

        TimeAccumulator -= PhysicsStep;
    }

    UpdateMesh();
}

void AClothActor::GenerateMesh()
{
    Vertices.Reset();
    Triangles.Reset();
    Vertices.Reserve(Rows * Columns);
    Triangles.Reserve(6 * (Rows - 1) * (Columns - 1));

    for (int32 Row = 0; Row < Rows; ++Row)
    {
        for (int32 Col = 0; Col < Columns; ++Col)
        {
            Vertices.Emplace(0.0, Col * Spacing, -Row * Spacing);
        }
    }

    for (int32 Row = 0; Row < Rows - 1; ++Row)
    {
        for (int32 Col = 0; Col < Columns - 1; ++Col)
        {
            const int32 A = Row * Columns + Col;
            const int32 B = A + 1;
            const int32 C = A + Columns;
            const int32 D = C + 1;

            Triangles.Append({ A, B, C, B, D, C });
        }
    }

    CalculateNormals();

    ClothMesh->CreateMeshSection(
        0,
        Vertices,
        Triangles,
        Normals,
        TArray<FVector2D>(),
        TArray<FColor>(),
        TArray<FProcMeshTangent>(),
        false
    );
}

void AClothActor::InitializePhysics()
{
    Springs.Reset();

    Velocities.Init(FVector::ZeroVector, Vertices.Num());
    Forces.Init(FVector::ZeroVector, Vertices.Num());
    Pinned.Init(false, Vertices.Num());

    for (int32 Row = 0; Row < Rows; ++Row)
    {
        for (int32 Col = 0; Col < Columns; ++Col)
        {
            const int32 Index = Row * Columns + Col;

            const bool bEdgeColumn = Col == 0 || Col == Columns - 1;
            Pinned[Index] = Row == 0 && (!bPinCornersOnly || bEdgeColumn);

            if (Col < Columns - 1)
                AddSpring(Index, Index + 1);

            if (Row < Rows - 1)
                AddSpring(Index, Index + Columns);

            if (Row < Rows - 1 && Col < Columns - 1)
            {
                AddSpring(Index, Index + Columns + 1);
                AddSpring(Index + 1, Index + Columns);
            }
        }
    }
}

void AClothActor::AddSpring(int32 A, int32 B)
{
    const double RestLength = FVector::Dist(Vertices[A], Vertices[B]);

    Springs.Add({ A, B, RestLength });
}

void AClothActor::CalculateForces()
{
    const FVector Gravity(0.0, 0.0, GravityZ);

    for (int32 i = 0; i < Vertices.Num(); ++i)
    {
        Forces[i] = ParticleMass * Gravity;
        Forces[i] -= Damping * Velocities[i];
    }

    for (const FClothSpring& Spring : Springs)
    {
        const int32 A = Spring.A;
        const int32 B = Spring.B;

        const FVector Delta = Vertices[B] - Vertices[A];

        const double Length = Delta.Size();
        if (Length <= UE_SMALL_NUMBER)
            continue;

        const double Extension = Length - Spring.RestLength;
        const FVector Force = (Stiffness * Extension / Length) * Delta;

        Forces[A] += Force;
        Forces[B] -= Force;
    }
}

void AClothActor::ApplyWind()
{
    const double Time = GetWorld()->GetTimeSeconds();

    for (int32 i = 0; i < Triangles.Num(); i += 3)
    {
        const int32 A = Triangles[i];
        const int32 B = Triangles[i + 1];
        const int32 C = Triangles[i + 2];

        const FVector Edge1 = Vertices[B] - Vertices[A];
        const FVector Edge2 = Vertices[C] - Vertices[A];

        const FVector Cross = FVector::CrossProduct(Edge2, Edge1);

        const double DoubleArea = Cross.Size();
        if (DoubleArea <= UE_SMALL_NUMBER)
            continue;

        const double Area = DoubleArea * 0.5;
        const FVector Normal = Cross / DoubleArea;

        FVector TriangleVelocity =
            (Velocities[A] + Velocities[B] + Velocities[C]) / 3.0;

        const FVector Center = (Vertices[A] + Vertices[B] + Vertices[C]) / 3.0;

        const float Noise = FMath::PerlinNoise3D(FVector(
            Center.Y * GustSpatialScale,
            Center.Z * GustSpatialScale,
            Time * GustTimeScale
        ));

        const FVector LocalWind = WindVelocity * (1.0 + GustAmplitude * Noise);

        const FVector RelativeVelocity = LocalWind - TriangleVelocity;

        double NormalVelocity =
            FVector::DotProduct(RelativeVelocity, Normal);

        const FVector WindForce = 0.5 * AirDensity
            * DragCoefficient
            * Area
            * NormalVelocity
            * FMath::Abs(NormalVelocity)
            * Normal;

        const FVector VertexForce = WindForce / 3.0;
        Forces[A] += VertexForce;
        Forces[B] += VertexForce;
        Forces[C] += VertexForce;
    }
}

void AClothActor::Integrate(double DeltaTime)
{
    for (int32 i = 0; i < Vertices.Num(); ++i)
    {
        if (Pinned[i])
            continue;

        const FVector Acceleration = Forces[i] / ParticleMass;

        Velocities[i] += Acceleration * DeltaTime;
        Vertices[i] += Velocities[i] * DeltaTime;
    }
}

void AClothActor::ResolveSphereCollision()
{
    if (!IsValid(CollisionSphere) || SphereRadius <= 0.0f)
        return;

    const FVector Center = GetActorTransform().InverseTransformPosition(
        CollisionSphere->GetActorLocation()
    );

    for (int32 i = 0; i < Vertices.Num(); ++i)
    {
        if (Pinned[i])
            continue;

        const FVector Delta = Vertices[i] - Center;
        const double Distance = Delta.Size();

        if (Distance >= SphereRadius)
            continue;

        const FVector Normal = Distance > KINDA_SMALL_NUMBER
            ? Delta / Distance
            : FVector::ForwardVector;

        Vertices[i] = Center + Normal * SphereRadius;

        double NormalVelocity =
            FVector::DotProduct(Velocities[i], Normal);

        if (NormalVelocity < 0.0)
        {
            Velocities[i] -= NormalVelocity * Normal;
        }
    }
}

void AClothActor::CalculateNormals()
{
    Normals.Init(FVector::ZeroVector, Vertices.Num());

    for (int32 i = 0; i < Triangles.Num(); i += 3)
    {
        const int32 A = Triangles[i];
        const int32 B = Triangles[i + 1];
        const int32 C = Triangles[i + 2];

        const FVector Edge1 = Vertices[B] - Vertices[A];
        const FVector Edge2 = Vertices[C] - Vertices[A];

        const FVector Normal = FVector::CrossProduct(Edge2, Edge1);

        Normals[A] += Normal;
        Normals[B] += Normal;
        Normals[C] += Normal;
    }

    for (FVector& Normal : Normals)
    {
        Normal.Normalize();
    }
}

void AClothActor::UpdateMesh()
{
    CalculateNormals();

    ClothMesh->UpdateMeshSection(
        0,
        Vertices,
        Normals,
        TArray<FVector2D>(),
        TArray<FColor>(),
        TArray<FProcMeshTangent>()
    );
}
