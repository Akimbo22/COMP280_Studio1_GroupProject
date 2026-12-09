#include "S1DungeonDuoFeedback.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    uint32 ReadLE(const uint8* P, int32 Count)
    {
        uint32 Value = 0;
        for (int32 I = 0; I < Count; ++I) Value |= static_cast<uint32>(P[I]) << (8 * I);
        return Value;
    }
    bool LoadDuoWave(const FString& Path, TArray<uint8>& Bytes, int32& DataOffset, int32& DataSize, int32& Rate, int32& Channels)
    {
        const int64 Size = IFileManager::Get().FileSize(*Path);
        if (Size < 44 || Size > 20 * 1024 * 1024 || !FFileHelper::LoadFileToArray(Bytes, *Path)) return false;
        const uint8* B = Bytes.GetData();
        if (FMemory::Memcmp(B, "RIFF", 4) || FMemory::Memcmp(B+8, "WAVE", 4)) return false;
        bool bFormat = false;
        DataOffset = DataSize = 0;
        for (int64 Pos = 12; Pos + 8 <= Bytes.Num();)
        {
            const uint32 Chunk = ReadLE(B+Pos+4, 4);
            const int64 Start = Pos+8;
            if (Start + Chunk > Bytes.Num()) return false;
            if (FMemory::Memcmp(B+Pos, "fmt ", 4) == 0 && Chunk >= 16)
            {
                Channels = static_cast<int32>(ReadLE(B+Start+2, 2));
                Rate = static_cast<int32>(ReadLE(B+Start+4, 4));
                bFormat = ReadLE(B+Start, 2) == 1 && ReadLE(B+Start+14, 2) == 16 &&
                    (Channels == 1 || Channels == 2) && Rate >= 8000 && Rate <= 96000;
            }
            else if (FMemory::Memcmp(B+Pos, "data", 4) == 0)
            { DataOffset = static_cast<int32>(Start); DataSize = static_cast<int32>(Chunk); }
            Pos = Start + Chunk + (Chunk & 1u);
        }
        return bFormat && DataSize > 0 && DataSize % (2*Channels) == 0;
    }
    void PlayPCM(AActor* Source, const uint8* Data, int32 Size, int32 Rate, int32 Channels, bool bLocal)
    {
        const float Duration = static_cast<float>(Size) / (Rate*Channels*2);
        USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(GetTransientPackage());
        Wave->SetSampleRate(Rate); Wave->NumChannels = Channels; Wave->Duration = Duration; Wave->bLooping = false;
        Wave->QueueAudio(Data, Size);
        UAudioComponent* Audio = bLocal ? UGameplayStatics::SpawnSound2D(Source, Wave, .75f) :
            UGameplayStatics::SpawnSoundAtLocation(Source, Wave, Source->GetActorLocation(), FRotator::ZeroRotator, .75f);
        if (Audio)
        {
            const TWeakObjectPtr<UAudioComponent> WeakAudio(Audio);
            FTimerHandle Cleanup;
            Source->GetWorld()->GetTimerManager().SetTimer(Cleanup, FTimerDelegate::CreateLambda([WeakAudio]()
            { if (UAudioComponent* AC = WeakAudio.Get()) AC->Stop(); }), Duration+.12f, false);
        }
    }
    const TCHAR* SlotName(uint8 Kind)
    {
        switch (Kind)
        {
            case 0: return TEXT("Jump");
            case 1: case 2: return TEXT("Primary");
            case 3: case 4: return TEXT("Secondary");
            case 5: return TEXT("Hit");
            case 6: return TEXT("Death");
            case 7: return TEXT("Heal");
            case 8: return TEXT("Gold");
            default: return TEXT("Primary");
        }
    }
}
void S1DuoFeedback::Play(AActor* Source, USoundBase* Override, uint8 Kind, const FString& Folder)
{
    if (!IsValid(Source) || !Source->GetWorld() || Source->GetNetMode() == NM_DedicatedServer) return;
    if (Override) { UGameplayStatics::PlaySoundAtLocation(Source, Override, Source->GetActorLocation()); return; }
    if (!Folder.IsEmpty())
    {
        const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("DuoMedia/Audio"), Folder,
            FString(SlotName(Kind)) + TEXT(".wav"));
        TArray<uint8> Bytes;
        int32 Offset = 0, Size = 0, RateIn = 0, Channels = 0;
        if (LoadDuoWave(Path, Bytes, Offset, Size, RateIn, Channels))
        { PlayPCM(Source, Bytes.GetData()+Offset, Size, RateIn, Channels, Kind == 8); return; }
    }
    // Original synthesized one-shots: no external sound assets or licenses required.
    constexpr int32 Rate = 24000;
    const float Length = Kind == 6 ? .65f : (Kind == 3 || Kind == 7 || Kind == 8 ? .5f : .28f);
    const int32 Samples = FMath::RoundToInt(Length * Rate);
    TArray<int16> PCM; PCM.SetNumUninitialized(Samples);
    FRandomStream Noise(251 + Kind * 97);
    float Phase = 0.f, SmoothNoise = 0.f;
    for (int32 i=0; i<Samples; ++i)
    {
        const float T = static_cast<float>(i) / Rate, U = T / Length;
        const float Attack = FMath::Min(1.f, T / .012f);
        const float Env = Attack * FMath::Square(1.f - U);
        SmoothNoise = .76f * SmoothNoise + .24f * Noise.FRandRange(-1.f, 1.f);
        float Freq = 200.f, Mix = 0.5f;
        switch (Kind)
        {
            case 0: Freq = 150.f + 240.f*U; Mix = .5f; break;
            case 1: Freq = 950.f - 660.f*U; Mix = .15f; break;
            case 2: Freq = 430.f - 260.f*U; Mix = .85f; break;
            case 3: Freq = 240.f + 450.f*U; Mix = .28f; break;
            case 4: Freq = 125.f - 65.f*U; Mix = .7f; break;
            case 5: Freq = 110.f - 40.f*U; Mix = .8f; break;
            case 6: Freq = 180.f - 105.f*U; Mix = .5f; break;
            case 8: case 7: Freq = U < .28f ? 523.f : (U < .55f ? 659.f : 784.f); Mix = .04f; break;
        }
        Phase += 2.f * PI * Freq / Rate;
        const float Tone = .75f*FMath::Sin(Phase) + .25f*FMath::Sin(Phase*2.03f);
        PCM[i] = static_cast<int16>(FMath::Clamp(Env*((1.f-Mix)*Tone + Mix*SmoothNoise)*.45f, -1.f, 1.f)*32767.f);
    }
    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(GetTransientPackage());
    Wave->SetSampleRate(Rate); Wave->NumChannels = 1; Wave->Duration = Length; Wave->bLooping = false;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num()*sizeof(int16));
    // Manual stop prevents procedural underflow from leaving a live audio component.
    if (UAudioComponent* Audio = UGameplayStatics::SpawnSoundAtLocation(Source, Wave, Source->GetActorLocation(), FRotator::ZeroRotator, .75f))
    {
        const TWeakObjectPtr<UAudioComponent> WeakAudio(Audio);
        FTimerHandle Cleanup;
        Source->GetWorld()->GetTimerManager().SetTimer(Cleanup, FTimerDelegate::CreateLambda([WeakAudio]()
        { if (UAudioComponent* AC = WeakAudio.Get()) AC->Stop(); }), Length + .12f, false);
    }
}
AS1DungeonDuoBurstFX::AS1DungeonDuoBurstFX()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("FXRoot"));
    Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
    Flash->SetupAttachment(RootComponent);
    Flash->SetRelativeLocation(FVector(0,0,50));
    Flash->SetCastShadows(false);
    Flash->SetIntensity(0.f);
    Flash->SetAttenuationRadius(550.f);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    ParticleMesh = Sphere.Object;
    InitialLifeSpan = 1.1f;
}
void AS1DungeonDuoBurstFX::StartBurst(bool bMage, float Range)
{
    if (bStarted) return;
    bStarted = true; bMagic = bMage; Radius = FMath::Max(50.f, Range);
    const FLinearColor Color = bMagic ? FLinearColor(.12f,.8f,1.f) : FLinearColor(1.f,.36f,.055f);
    Flash->SetLightColor(Color); Flash->SetIntensity(2800.f);
    if (!ParticleMesh) return;
    // First 24 particles form the damage footprint; remaining ones are rising sparks.
    constexpr int32 Count = 42;
    for (int32 i=0; i<Count; ++i)
    {
        const float U = static_cast<float>(i % 24) / (bMagic ? 24.f : 23.f);
        const float Angle = bMagic ? 2.f*PI*U : FMath::DegreesToRadians(-60.f + U*120.f);
        Directions.Add(FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.f));
        UStaticMeshComponent* Particle = NewObject<UStaticMeshComponent>(this);
        AddInstanceComponent(Particle);
        Particle->SetupAttachment(RootComponent);
        Particle->SetStaticMesh(ParticleMesh);
        Particle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Particle->SetGenerateOverlapEvents(false);
        Particle->SetCastShadow(false);
        Particle->RegisterComponent();
        if (UMaterialInstanceDynamic* MID = Particle->CreateAndSetMaterialInstanceDynamic(0)) MID->SetVectorParameterValue(FName(TEXT("Color")), Color);
        Particle->SetRelativeScale3D(FVector(.05f));
        Particles.Add(Particle);
    }
}
void AS1DungeonDuoBurstFX::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bStarted) return;
    Age += DeltaSeconds;
    const float U = FMath::Clamp(Age/.75f,0.f,1.f);
    const float Expand = FMath::Min(1.f, U*1.8f);
    Flash->SetIntensity(2800.f*FMath::Square(1.f-U));
    for (int32 i=0; i<Particles.Num(); ++i)
    {
        UStaticMeshComponent* Particle = Particles[i];
        const bool bSpark = i >= 24;
        const float Dist = Radius * Expand * (bSpark ? (.35f + .1f*(i%6)) : 1.f);
        const float Height = bSpark ? 15.f + (90.f + 12.f*(i%5))*FMath::Sin(U*PI) : 8.f + 15.f*U;
        Particle->SetRelativeLocation(Directions[i]*Dist + FVector(0,0,Height));
        const float Size = (bSpark ? .085f : .14f) * FMath::Max(.01f, 1.f-U);
        Particle->SetRelativeScale3D(FVector(Size,Size,bSpark ? Size*2.5f : Size*.55f));
    }
    if (U >= 1.f) Destroy();
}
