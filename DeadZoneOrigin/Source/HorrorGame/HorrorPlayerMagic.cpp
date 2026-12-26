#include "HorrorPlayer.h"
#include "DZCatFamiliar.h"
#include "DZSabrinaMagicFX.h"
#include "DZWeatherDirector.h"
#include "HorrorEnemy.h"
#include "HorrorSpawner.h"
#include "HorrorCore.h"
#include "DZNestWeakPoint.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

namespace {
struct FMagicSpec { const TCHAR* Name; float Cost; float Delay; };
constexpr FMagicSpec Spells[]={
    {TEXT("Pekelný oheň"),20,1.8f},{TEXT("Řetězové blesky"),27,3.f},{TEXT("Telekineze"),18,2.f},
    {TEXT("Uzdravení"),27,6.f},{TEXT("Ochranná bariéra"),22,7.f},{TEXT("Zastavení času"),35,10.f},
    {TEXT("Vymítání"),33,5.f},{TEXT("Čarodějný zrak"),7,2.f},{TEXT("Astrální projekce"),10,4.f},
    {TEXT("Teleportace"),22,6.f},{TEXT("Levitace"),25,9.f},{TEXT("Iluze"),24,8.f},
    {TEXT("Obnova života"),60,30.f},{TEXT("Bouře"),45,12.f},{TEXT("Velký rituál"),75,18.f}};
constexpr int32 SpellCount=UE_ARRAY_COUNT(Spells);
bool IsMagicTarget(AActor* Actor)
{
    if(!IsValid(Actor)||Actor->IsActorBeingDestroyed()) return false;
    if(auto* Enemy=Cast<AHorrorEnemy>(Actor)) return !Enemy->IsDead();
    return Actor->IsA<AHorrorSpawner>() || Actor->IsA<AHorrorCore>() || Actor->IsA<ADZNestWeakPoint>();
}
}

FString AHorrorPlayer::GetMagicSpellName() const { return Spells[FMath::Clamp(MagicIndex,0,SpellCount-1)].Name; }
void AHorrorPlayer::CycleSabrinaSpell()
{
    if(bDead) return;
    MagicIndex=(MagicIndex+1)%SpellCount;
}
void AHorrorPlayer::CommandSabrinaFollow()
{
    if(!bDead) if(auto* Cat=Cast<ADZCatFamiliar>(UGameplayStatics::GetActorOfClass(this,ADZCatFamiliar::StaticClass()))) Cat->ToggleFollow();
}
void AHorrorPlayer::CommandSabrinaSummon()
{
    if(bDead) return;
    if(auto* Cat=Cast<ADZCatFamiliar>(UGameplayStatics::GetActorOfClass(this,ADZCatFamiliar::StaticClass())))
        ShowLootMessage(Cat->Recall(this)?TEXT("Kocour se vrátil k tobě."):TEXT("Kocour zde nemá bezpečné místo."));
}
void AHorrorPlayer::TickMagic(float Dt)
{
    MagicCharge=FMath::Min(100.f,MagicCharge+5.5f*Dt);
    MagicCooldown=FMath::Max(0.f,MagicCooldown-Dt);
    MagicCastTime=FMath::Max(0.f,MagicCastTime-Dt);
    if(MagicLevitation>0.f)
    {
        MagicLevitation=FMath::Max(0.f,MagicLevitation-Dt);
        if(GetCharacterMovement()->IsFalling())
        {
            FVector V=GetCharacterMovement()->Velocity;
            V.Z=FMath::Max(V.Z,-160.f);
            GetCharacterMovement()->Velocity=V;
        }
    }
}
void AHorrorPlayer::CommandSabrinaCast()
{
    if(bDead || bInventoryVisible || bWorldMapVisible || bPrivateMomentPlaying || !Controller || IsHidden()) return;
    const int32 Index=FMath::Clamp(MagicIndex,0,SpellCount-1);
    const FMagicSpec& Spell=Spells[Index];
    if(MagicCooldown>0.f || MagicCharge<Spell.Cost){ShowLootMessage(TEXT("Magie se obnovuje."));return;}
    FVector ViewOrigin; FRotator ViewRotation; Controller->GetPlayerViewPoint(ViewOrigin,ViewRotation);
    const FVector Aim=ViewRotation.Vector();
    const FVector Hands=GetActorLocation()+GetActorForwardVector()*35.f+FVector(0,0,40);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PlayerMagic),true,this);
    if(auto* Cat=UGameplayStatics::GetActorOfClass(this,ADZCatFamiliar::StaticClass())) Params.AddIgnoredActor(Cat);
    FHitResult Hit;
    GetWorld()->LineTraceSingleByChannel(Hit,ViewOrigin,ViewOrigin+Aim*5500.f,ECC_Visibility,Params);
    AActor* Target=IsMagicTarget(Hit.GetActor())?Hit.GetActor():nullptr;
    TArray<AActor*> Enemies,Nests;
    UGameplayStatics::GetAllActorsOfClass(this,AHorrorEnemy::StaticClass(),Enemies);
    UGameplayStatics::GetAllActorsOfClass(this,AHorrorSpawner::StaticClass(),Nests);
    auto Visible=[&](AActor* Candidate)
    {
        FHitResult Block;
        return !GetWorld()->LineTraceSingleByChannel(Block,Hands,Candidate->GetActorLocation(),ECC_Visibility,Params) || Block.GetActor()==Candidate;
    };
    if(Target && !Visible(Target)) Target=nullptr;
    if(!Target)
    {
        float Best=4200.f;
        for(AActor* Candidate:Enemies)
        {
            if(!IsMagicTarget(Candidate)) continue;
            const FVector Delta=Candidate->GetActorLocation()-Hands;
            if(Delta.Size()<Best && FVector::DotProduct(Aim,Delta.GetSafeNormal())>.80f && Visible(Candidate))
            {Target=Candidate; Best=Delta.Size();}
        }
    }
    const FLinearColor Violet(.57f,.23f,1.f), Blue(.17f,.54f,1.f), Gold(1.f,.68f,.18f), Fire(1.f,.18f,.035f);
    auto FX=[&](FVector Start,FVector End,FLinearColor Color,float Radius)
    { if(auto* Effect=GetWorld()->SpawnActor<ADZSabrinaMagicFX>(Start,FRotator::ZeroRotator)) Effect->SetupSpell(End,Color,Radius); };
    auto Damage=[&](AActor* Victim,float Amount,FLinearColor Color)
    {
        if(!IsMagicTarget(Victim)) return;
        FX(Hands,Victim->GetActorLocation(),Color,1.35f);
        UGameplayStatics::ApplyDamage(Victim,Amount,Controller,this,nullptr);
    };
    auto Nearby=[&](AActor* Candidate,float Range)
    {return IsMagicTarget(Candidate)&&FVector::DistSquared(Hands,Candidate->GetActorLocation())<Range*Range&&Visible(Candidate);};
    bool Success=true;
    switch(Index)
    {
    case 0:
        if(!Target){Success=false;break;} Damage(Target,180.f,Fire);break;
    case 1:
        if(!Target){Success=false;break;}
        {const FVector Center=Target->GetActorLocation(); Damage(Target,190.f,Blue);int32 Count=0;
        for(AActor* Actor:Enemies) if(Actor!=Target&&Nearby(Actor,4500.f)&&FVector::DistSquared(Center,Actor->GetActorLocation())<1100.f*1100.f)
        {Damage(Actor,85.f,Blue);if(++Count>=3)break;}}break;
    case 2:
        if(auto* Enemy=Cast<AHorrorEnemy>(Target))
        {Enemy->LaunchCharacter((Enemy->GetActorLocation()-Hands).GetSafeNormal()*1100.f+FVector(0,0,460),true,true);Damage(Enemy,90.f,Violet);}
        else Success=false;break;
    case 3:
        if(Health>=MaxHealth){Success=false;break;} RestoreMagicHealth(45.f);FX(Hands,GetActorLocation(),Gold,1.5f);break;
    case 4:
        GrantWitchShield(12.f);FX(Hands,Hands,Blue,2.1f);break;
    case 5:
        for(AActor* Actor:Enemies) if(Nearby(Actor,2000.f)) Cast<AHorrorEnemy>(Actor)->ApplyTimeSnare(5.f);
        FX(Hands,Hands,Blue,2.7f);break;
    case 6:
        if(!Target){Success=false;break;} Damage(Target,340.f,Gold); break;
    case 7: case 8:
        {AActor* Nearest=nullptr;float Best=TNumericLimits<float>::Max();
        for(AActor* Nest:Nests) if(IsValid(Nest)&&FVector::DistSquared(Hands,Nest->GetActorLocation())<Best){Nearest=Nest;Best=FVector::DistSquared(Hands,Nest->GetActorLocation());}
        if(!Nearest){Success=false;break;}
        const FVector Direction=(Nearest->GetActorLocation()-Hands).GetSafeNormal();
        FX(Hands,Hands+Direction*FMath::Min(1500.f,FMath::Sqrt(Best)),Violet,1.4f);
        ShowLootMessage(FString::Printf(TEXT("Hnízdo: %.0f m | sleduj fialovou stopu"),FMath::Sqrt(Best)/100.f));}break;
    case 9:
        {const FVector Desired=GetActorLocation()+Aim.GetSafeNormal2D()*850.f;
        FHitResult Floor;const float Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const float Radius=GetCapsuleComponent()->GetScaledCapsuleRadius();
        FHitResult Wall; const FCollisionShape Capsule=FCollisionShape::MakeCapsule(Radius,Half);
        if(GetWorld()->SweepSingleByChannel(Wall,GetActorLocation(),Desired,FQuat::Identity,ECC_Pawn,Capsule,Params) ||
           !GetWorld()->LineTraceSingleByChannel(Floor,Desired+FVector(0,0,180),Desired-FVector(0,0,900),ECC_Visibility,Params) ||
           Floor.ImpactNormal.Z<.65f){Success=false;break;}
        const FVector Destination=Floor.ImpactPoint+FVector(0,0,Half+4.f);
        if(GetWorld()->OverlapBlockingTestByChannel(Destination,FQuat::Identity,ECC_Pawn,Capsule,Params)||!TeleportTo(Destination,GetActorRotation())){Success=false;break;}
        FX(Hands,GetActorLocation(),Violet,1.7f);}break;
    case 10:
        if(bGrappling || bGliding){Success=false;break;}
        MagicLevitation=5.f;LaunchCharacter(FVector(0,0,680),false,true);FX(Hands,Hands+FVector(0,0,200),Violet,1.8f);break;
    case 11:
        {const FVector Decoy=Hands+Aim.GetSafeNormal2D()*700.f;
        for(AActor* Actor:Enemies) if(Nearby(Actor,1800.f)) Cast<AHorrorEnemy>(Actor)->ApplyIllusion(Decoy,8.f);
        FX(Hands,Decoy,Violet,2.1f);}break;
    case 12:
        if(Health>40.f){Success=false;break;} RestoreMagicHealth(55.f);GrantWitchShield(7.f);FX(Hands,Hands,Gold,2.2f);break;
    case 13:
        {auto* Weather=Cast<ADZWeatherDirector>(UGameplayStatics::GetActorOfClass(this,ADZWeatherDirector::StaticClass()));
        if(Weather&&Weather->CalmStormByMagic()){FX(Hands,Hands+FVector(0,0,1800),Blue,2.4f);break;}
        int32 Count=0;for(AActor* Actor:Enemies) if(Nearby(Actor,2300.f)){Damage(Actor,145.f,Blue);if(++Count>=7)break;}
        Success=Count>0;}break;
    case 14:
        if(!Target||Cast<AHorrorEnemy>(Target)){Success=false;break;} Damage(Target,800.f,Fire);break;
    default: Success=false;break;
    }
    if(!Success){ShowLootMessage(TEXT("Kouzlo nyní nemá vhodný cíl nebo bezpečný prostor."));return;}
    MagicCharge-=Spell.Cost; MagicCooldown=Spell.Delay;
    if(D8PlayerCast && bD8RiggedPlayer)
    {
        MagicCastTime=FMath::Clamp(D8PlayerCast->GetPlayLength(),.2f,2.f);
        GetMesh()->PlayAnimation(D8PlayerCast,false); D8PlayerCurrent=D8PlayerCast;
    }
    if(Index!=7 && Index!=8) ShowLootMessage(FString::Printf(TEXT("Sesláno: %s"),Spell.Name));
}
