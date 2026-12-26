#include "HorrorGameMode.h"
#include "HorrorPlayer.h"
#include "HorrorHUD.h"
#include "HorrorWorldDirector.h"
#include "HorrorSpawner.h"
#include "HorrorCore.h"
#include "DeadZoneSaveGame.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
AHorrorGameMode::AHorrorGameMode()
{
    DefaultPawnClass=AHorrorPlayer::StaticClass();
    HUDClass=AHorrorHUD::StaticClass();
}
void AHorrorGameMode::StartPlay()
{
    if (GetWorld() && !UGameplayStatics::GetActorOfClass(this,APlayerStart::StaticClass()))
        GetWorld()->SpawnActor<APlayerStart>(FVector(0,0,450),FRotator::ZeroRotator);
    Super::StartPlay();
}
void AHorrorGameMode::BeginPlay()
{
    Super::BeginPlay();
    WorldDirector=Cast<AHorrorWorldDirector>(UGameplayStatics::GetActorOfClass(this,AHorrorWorldDirector::StaticClass()));
    if (!WorldDirector) WorldDirector=GetWorld()->SpawnActor<AHorrorWorldDirector>();
    if (WorldDirector) WorldDirector->GenerateWorld();
    TArray<AActor*> Spawners;
    UGameplayStatics::GetAllActorsOfClass(this,AHorrorSpawner::StaticClass(),Spawners);
    SpawnersRemaining=Spawners.Num();
    UDeadZoneSaveGame* Existing=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
    SpawnersTotal=SpawnersRemaining+(Existing?Existing->DestroyedNestIds.Num():0);
    for (AActor* A:Spawners)
        if (AHorrorSpawner* Spawner=Cast<AHorrorSpawner>(A)) Spawner->OnSpawnerDestroyed.AddDynamic(this,&AHorrorGameMode::OnSpawnerDestroyed);
    // Many mega nests have their own inner core; ONLY the world endgame core
    // should count as the last objective / game victory.
    TArray<AActor*> AllCores;
    UGameplayStatics::GetAllActorsOfClass(this,AHorrorCore::StaticClass(),AllCores);
    for(AActor* Candidate : AllCores)
    {
        AHorrorCore* Found=Cast<AHorrorCore>(Candidate);
        if(Found && !Found->bEmbeddedNestCore) { Core=Found; break; }
    }
    if (Core) Core->OnCoreDestroyed.AddDynamic(this,&AHorrorGameMode::OnCoreDestroyed);
    if (SpawnersRemaining==0)
    {
        bCoreExposed=true;
        if (Core) Core->SetVulnerable(true);
    }
}
void AHorrorGameMode::OnSpawnerDestroyed(AHorrorSpawner* Spawner)
{
    if (!Spawner || bVictory) return;
    SpawnersRemaining=FMath::Max(0,SpawnersRemaining-1);
    UDeadZoneSaveGame* Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DeadZoneAutosave"),0));
    if (!Save) Save=Cast<UDeadZoneSaveGame>(UGameplayStatics::CreateSaveGameObject(UDeadZoneSaveGame::StaticClass()));
    if (Save && Spawner->NestId>=0)
    {
        Save->DestroyedNestIds.AddUnique(Spawner->NestId);
        UGameplayStatics::SaveGameToSlot(Save,TEXT("DeadZoneAutosave"),0);
    }
    if (AHorrorPlayer* Player=Cast<AHorrorPlayer>(UGameplayStatics::GetPlayerPawn(this,0))) Player->AddSupplies();
    if (SpawnersRemaining==0)
    {
        bCoreExposed=true;
        if (Core) Core->SetVulnerable(true);
        OnAllSpawnersDestroyed();
    }
}
void AHorrorGameMode::OnCoreDestroyed()
{
    bVictory=true;
    OnVictory();
}
