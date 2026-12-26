#include "HorrorHUD.h"
#include "HorrorGameMode.h"
#include "HorrorPlayer.h"
#include "DZVehicle.h"
#include "HorrorSpawner.h"
#include "DZMegaNestZone.h"
#include "HorrorCore.h"
#include "DZCatFamiliar.h"
#include "DZGarage.h"
#include "HorrorWorldDirector.h"
#include "DZWeatherDirector.h"
#include "DZStoryDirector.h"
#include "DeadZoneVisuals.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
void AHorrorHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GEngine) return;
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const FLinearColor White(.87f,.91f,.89f),Red(1.f,.17f,.12f),Muted(.6f,.71f,.69f);
    AHorrorGameMode* Mode=Cast<AHorrorGameMode>(UGameplayStatics::GetGameMode(this));
    APawn* Controlled=UGameplayStatics::GetPlayerPawn(this,0);
    ADZVehicle* Vehicle=Cast<ADZVehicle>(Controlled);
    AHorrorPlayer* Player=Vehicle?Vehicle->GetDriver():Cast<AHorrorPlayer>(Controlled);
    if (!Mode || !Player) return;
    // An explicit setup warning prevents the placeholder geometry from being mistaken
    // for the imported assets. This also appears after a failed GLB import.
    if (!Player->HasHeroRig() ||
        !DeadZoneVisuals::CharacterMesh(TEXT("ZombieHuman"),TEXT("Head")))
    {
        DrawRect(FLinearColor(.20f,.055f,.04f,.92f),W*.19f,15.f,W*.62f,54.f);
        DrawText(TEXT("CHYBÍ MODELY – spusť jednotný import D14 v Unreal Editoru"),
            FLinearColor(1.f,.95f,.86f),W*.20f,29.f,GEngine->GetSmallFont(),1.18f);
    }
    {
        const float WX=FMath::Max(16.f,W-470.f), WY=25.f;
        DrawRect(FLinearColor(.035f,.023f,.058f,.91f),WX,WY,450,132);
        DrawText(TEXT("ČARODĚJKA  |  MAGIE"),FLinearColor(.82f,.72f,1.f),WX+12,WY+9,GEngine->GetSmallFont(),1.15f);
        DrawRect(FLinearColor(.15f,.09f,.19f),WX+12,WY+34,250,8);
        DrawRect(FLinearColor(.63f,.34f,.93f),WX+12,WY+34,250*Player->GetMagicCharge()/100.f,8);
        DrawText(FString::Printf(TEXT("%.0f / 100  |  %.1f s"),Player->GetMagicCharge(),Player->GetMagicCooldown()),White,WX+274,WY+30,GEngine->GetSmallFont(),.95f);
        DrawText(FString::Printf(TEXT("L: %s  |  J: seslat"),*Player->GetMagicSpellName()),Muted,WX+12,WY+51,GEngine->GetSmallFont(),1.f);
        if(auto* Cat=Cast<ADZCatFamiliar>(UGameplayStatics::GetActorOfClass(this,ADZCatFamiliar::StaticClass())))
            DrawText(FString::Printf(TEXT("SALEM: %s"),*Cat->GetStatus()),FLinearColor(.96f,.80f,.48f),WX+12,WY+76,GEngine->GetSmallFont(),1.f);
        DrawText(TEXT("I: následuj / čekej   K: přivolat"),Muted,WX+12,WY+105,GEngine->GetSmallFont(),.95f);
    }
    if(Player->GetWitchShieldSeconds()>0.f)
        DrawText(FString::Printf(TEXT("ČARODĚJNÝ ŠTÍT: %.0f s"),Player->GetWitchShieldSeconds()),FLinearColor(.48f,.7f,1.f),32,H-194,GEngine->GetSmallFont(),1.1f);
    // Independent story quest and live atmosphere information.
    if(ADZStoryDirector* Story=Cast<ADZStoryDirector>(UGameplayStatics::GetActorOfClass(this,ADZStoryDirector::StaticClass())))
    {
        const FString Quest=Story->GetQuestText();
        DrawRect(FLinearColor(.075f,.035f,.09f,.85f),W*.22f,H-250.f,W*.55f,62.f);
        DrawText(Quest,FLinearColor(.89f,.73f,1.f),W*.235f,H-233.f,GEngine->GetSmallFont(),1.07f);
        DrawText(FString::Printf(TEXT("OBLAST: %s  |  F6: dialog a rituál"),*Story->GetTownNameAt(Player->GetActorLocation())),Muted,W*.235f,H-210.f,GEngine->GetSmallFont(),.89f);
    }
    if(ADZWeatherDirector* Weather=Cast<ADZWeatherDirector>(UGameplayStatics::GetActorOfClass(this,ADZWeatherDirector::StaticClass())))
    {
        DrawRect(FLinearColor(.02f,.04f,.055f,.84f),W*.25f,16.f,W*.40f,34.f);
        DrawText(Weather->GetWeatherStatus(),FLinearColor(.75f,.83f,.94f),W*.26f,23.f,GEngine->GetSmallFont(),.92f);
    }
    // Crosshair
    if (!Player->IsDead() && !Mode->IsVictory())
    {
        DrawLine(W/2-9,H/2,W/2-3,H/2,Red,2);
        DrawLine(W/2+3,H/2,W/2+9,H/2,Red,2);
        DrawLine(W/2,H/2-9,W/2,H/2-3,Red,2);
        DrawLine(W/2,H/2+3,W/2,H/2+9,Red,2);
    }
    DrawRect(FLinearColor(.013f,.015f,.018f,.78f),20,20,450,137);
    DrawText(TEXT("D E A D   Z O N E   :   O R I G I N"),Red,35,31,GEngine->GetMediumFont(),1.25f);
    DrawText(FString::Printf(TEXT("Hnízda: %d / %d zničena"),Mode->SpawnersTotal-Mode->SpawnersRemaining,Mode->SpawnersTotal),White,35,71,GEngine->GetSmallFont(),1.25f);
    DrawText(Mode->IsCoreExposed()?TEXT("JÁDRO ODKRYTO  |  ZNIČ HO!"):TEXT("CÍL: ZNIČ VŠECHNA HNÍZDA"),Mode->IsCoreExposed()?Red:Muted,35,101,GEngine->GetSmallFont(),1.25f);
    if (Vehicle)
    {
        DrawRect(FLinearColor(.01f,.045f,.052f,.88f),W*.34f,H-151,W*.36f,129);
        DrawText(Vehicle->VehicleName(),White,W*.36f,H-139,GEngine->GetSmallFont(),1.20f);
        DrawText(FString::Printf(TEXT("PANCÍŘ %d / %d     RYCHLOST %d km/h"),FMath::RoundToInt(Vehicle->GetHealth()),FMath::RoundToInt(Vehicle->GetMaxHealth()),FMath::RoundToInt(Vehicle->GetSpeedKmh())),Muted,W*.36f,H-110,GEngine->GetSmallFont(),1.05f);
        DrawText(FString::Printf(TEXT("KULOMET  %d     X: VYSTOUPIT"),Vehicle->GetVehicleAmmo()),White,W*.36f,H-81,GEngine->GetSmallFont(),1.08f);
        if (Vehicle->IsAircraft()) DrawText(TEXT("WASD LET   SPACE VZHŮRU   CTRL DOLŮ"),Red,W*.36f,H-53,GEngine->GetSmallFont(),1.0f);
        else DrawText(TEXT("W/S PLYN  A/D ZATÁČENÍ  SHIFT TURBO"),Red,W*.36f,H-53,GEngine->GetSmallFont(),1.0f);
    }
    DrawRect(FLinearColor(.02f,.02f,.025f,.74f),20,H-154,385,136);
    DrawText(FString::Printf(TEXT("ZDRAVÍ  %d / %d"),FMath::RoundToInt(Player->GetHealth()),FMath::RoundToInt(Player->GetMaxHealth())),White,35,H-144,GEngine->GetMediumFont(),1.f);
    DrawRect(FLinearColor(.16f,.07f,.07f),35,H-115,270,14);
    DrawRect(Red,35,H-115,270.f*(Player->GetHealth()/Player->GetMaxHealth()),14);
    DrawText(FString::Printf(TEXT("VÝDRŽ  %d%%"),FMath::RoundToInt(Player->GetStamina())),Muted,35,H-88,GEngine->GetSmallFont(),1.25f);
    DrawText(FString::Printf(TEXT("%s %d/%d%s  |  GRANÁTY %d  |  LÉKÁRNY %d"),*Player->CurrentWeapon(),Player->GetAmmo(),Player->GetReserveAmmo(),Player->IsReloading()?TEXT(" [NABÍJÍ]"):TEXT(""),Player->GetGrenades(),Player->GetMedkits()),White,35,H-57,GEngine->GetSmallFont(),1.02f);
    DrawText(FString::Printf(TEXT("VĚŽE [T] %d   |   BARIKÁDY [B] %d   |   KLUZÁK [Q] %s"),Player->GetTurretKits(),Player->GetBarrierKits(),Player->IsGliding()?TEXT("AKTIVNÍ"):TEXT("")),Muted,35,H-32,GEngine->GetSmallFont(),1.05f);
    if (!Mode->IsVictory())
    {
        const FVector From=Controlled->GetActorLocation();
        FVector Objective=FVector::ZeroVector;
        float NearDist=TNumericLimits<float>::Max();
        AHorrorSpawner* ClosestNest=nullptr;
        if (Mode->IsCoreExposed() && Mode->GetCore())
        {
            Objective=Mode->GetCore()->GetActorLocation();
            NearDist=FVector::Dist2D(From,Objective);
        }
        else
        {
            TArray<AActor*> NestActors;
            UGameplayStatics::GetAllActorsOfClass(this,AHorrorSpawner::StaticClass(),NestActors);
            for (AActor* Nest:NestActors)
            {
                float D=FVector::Dist2D(From,Nest->GetActorLocation());
                if (D<NearDist) { NearDist=D; Objective=Nest->GetActorLocation(); ClosestNest=Cast<AHorrorSpawner>(Nest); }
            }
        }
        if (NearDist<TNumericLimits<float>::Max())
        {
            // Point to the next intact weak point, not to the geometric nest center.
            if(ClosestNest && ClosestNest->bMegaNest && NearDist < 25000.f)
            {
                if(const ADZMegaNestZone* MegaZone=ClosestNest->GetMegaZone())
                {
                    Objective=MegaZone->GetObjectiveWorldLocation(From);
                    NearDist=FVector::Dist2D(From,Objective);
                }
            }
            const FVector Dir=(Objective-From).GetSafeNormal2D();
            const float Dot=FVector::DotProduct(Controlled->GetActorForwardVector(),Dir);
            const float Cross=FVector::CrossProduct(Controlled->GetActorForwardVector(),Dir).Z;
            const TCHAR* Arrow=FMath::Abs(Cross)<.25f && Dot>.6f ? TEXT("PŘED TEBOU") : (Cross>0 ? TEXT("VLEVO") : TEXT("VPRAVO"));
            DrawRect(FLinearColor(.02f,.025f,.03f,.70f),W-365,24,343,95);
            DrawText(FString::Printf(TEXT("NEJBLIŽŠÍ CÍL:  %.0f m"),NearDist/100.f),Red,W-350,41,GEngine->GetMediumFont(),1.0f);
            DrawText(Arrow,White,W-350,78,GEngine->GetSmallFont(),1.25f);
            if(ClosestNest && ClosestNest->bMegaNest && NearDist < 25000.f)
            {
                if(ADZMegaNestZone* Zone=ClosestNest->GetMegaZone())
                {
                    DrawRect(FLinearColor(.11f,.02f,.07f,.91f),W*.5f-250.f,170.f,500.f,72.f);
                    DrawText(TEXT("MEGA HNÍZDO – UVNITŘ KARANTÉNNÍ KOPULE"),Red,W*.5f-233.f,178.f,GEngine->GetSmallFont(),1.05f);
                    DrawText(Zone->ObjectiveText(),White,W*.5f-233.f,212.f,GEngine->GetSmallFont(),1.07f);
                }
            }
        }
    }
    // Persistent economy & wearable gear
    DrawRect(FLinearColor(.018f,.027f,.03f,.85f),W-390.f,H-124.f,371.f,108.f);
    DrawText(FString::Printf(TEXT("HOTOVOST: %d Kč  |  PLÁTY: %d"),Player->GetCredits(),Player->GetArmorPlates()),FLinearColor(.92f,.81f,.39f),W-374.f,H-112.f,GEngine->GetSmallFont(),1.1f);
    DrawText(FString::Printf(TEXT("VESTA Lv%d (%.0f)  HELMA Lv%d (%.0f)"),Player->GetVestTier(),Player->GetVestCondition(),Player->GetHelmetTier(),Player->GetHelmetCondition()),White,W-374.f,H-81.f,GEngine->GetSmallFont(),1.02f);
    DrawText(FString::Printf(TEXT("BATOH Lv%d  |  M inventář  U výstroj  Y plát"),Player->GetBackpackTier()),Muted,W-374.f,H-48.f,GEngine->GetSmallFont(),.90f);
    if(!Vehicle)
    {
        const FString Hint=Player->GetInteractionHint();
        if(!Hint.IsEmpty())
        {
            DrawRect(FLinearColor(.025f,.04f,.045f,.89f),W*.5f-240.f,H*.5f+45.f,480.f,45.f);
            DrawText(Hint,FLinearColor(.85f,.92f,.59f),W*.5f-227.f,H*.5f+57.f,GEngine->GetSmallFont(),1.05f);
        }
    }
    if(Player->GetLootMessageSeconds()>0.f)
    {
        DrawRect(FLinearColor(.02f,.03f,.04f,.90f),W*.20f,H*.67f,W*.60f,46.f);
        DrawText(Player->GetLootMessage(),FLinearColor(.87f,.91f,.68f),W*.22f,H*.67f+11.f,GEngine->GetSmallFont(),1.03f);
    }
    if(Player->IsInventoryVisible() && !Vehicle)
    {
        const float IX=W*.5f-270.f, IY=H*.22f;
        DrawRect(FLinearColor(.018f,.023f,.025f,.95f),IX,IY,540.f,345.f);
        DrawText(TEXT("INVENTÁŘ / VÝSTROJ"),Red,IX+22,IY+18,GEngine->GetMediumFont(),1.12f);
        TArray<FString> InventoryLines;
        Player->GetInventorySummary().ParseIntoArrayLines(InventoryLines);
        for(int32 Line=0;Line<InventoryLines.Num();++Line)
            DrawText(InventoryLines[Line],White,IX+22,IY+57+Line*33.f,GEngine->GetSmallFont(),1.04f);
        DrawText(TEXT("1 pistole  2 puška  R nabít  U obléct  Y plát  M zavřít"),Muted,IX+22,IY+308,GEngine->GetSmallFont(),.92f);
    }
    if(Player->IsWorldMapVisible() && !Vehicle)
    {
        // Flat top-down 10km navigation map; these icons mark ACTUAL spawned gameplay actors.
        const float Side=FMath::Min(540.f,FMath::Min(W*.66f,H*.72f));
        const float MapX=W*.5f-Side*.5f, MapY=H*.5f-Side*.5f;
        const AHorrorWorldDirector* Director=Cast<AHorrorWorldDirector>(UGameplayStatics::GetActorOfClass(this,AHorrorWorldDirector::StaticClass()));
        const float Half=Director?Director->WorldHalfSize:500000.f;
        DrawRect(FLinearColor(.014f,.024f,.028f,.96f),MapX-22.f,MapY-58.f,Side+44.f,Side+92.f);
        DrawText(TEXT("MAPA SVĚTA | TAB zavřít"),FLinearColor(.87f,.90f,.72f),MapX,MapY-42.f,GEngine->GetMediumFont(),1.f);
        DrawRect(FLinearColor(.075f,.086f,.075f),MapX,MapY,Side,Side);
        // Coastal ocean on the island's four map boundaries. Exact coastline
        // still uses TerrainHeightAt() in the 3D terrain, not this HUD outline.
        const float CoastPx=Side*.048f;
        const FLinearColor SeaTint(.035f,.15f,.19f,1.f);
        DrawRect(SeaTint,MapX,MapY,Side,CoastPx);
        DrawRect(SeaTint,MapX,MapY+Side-CoastPx,Side,CoastPx);
        DrawRect(SeaTint,MapX,MapY,CoastPx,Side);
        DrawRect(SeaTint,MapX+Side-CoastPx,MapY,CoastPx,Side);
        auto MapPosition=[&](const FVector& Pos)->FVector2D
        {
            return FVector2D(MapX+FMath::Clamp((Pos.X+Half)/(Half*2.f),0.f,1.f)*Side,
                             MapY+FMath::Clamp((Half-Pos.Y)/(Half*2.f),0.f,1.f)*Side);
        };
        for(int32 K=1;K<10;++K)
        {
            const float D=Side*K/10.f;
            DrawLine(MapX+D,MapY,MapX+D,MapY+Side,FLinearColor(.13f,.16f,.15f),1);
            DrawLine(MapX,MapY+D,MapX+Side,MapY+D,FLinearColor(.13f,.16f,.15f),1);
        }
        // Show the same two rivers as the actual procedural world.
        // The map uses WorldDirector's exact river functions, not painted fake waterways.
        if(const AHorrorWorldDirector* Terrain=Cast<AHorrorWorldDirector>(
            UGameplayStatics::GetActorOfClass(this,AHorrorWorldDirector::StaticClass())))
        {
            const float MapHalf=Terrain->WorldHalfSize;
            const FLinearColor WaterTint(.13f,.53f,.69f,.95f);
            FVector2D LastMain=MapPosition(FVector(Terrain->MainRiverXAt(-MapHalf),-MapHalf,0));
            for(int32 I=1;I<=160;++I)
            {
                const float Y=FMath::Lerp(-MapHalf,MapHalf,(float)I/160.f);
                const FVector2D Next=MapPosition(FVector(Terrain->MainRiverXAt(Y),Y,0));
                DrawLine(LastMain.X,LastMain.Y,Next.X,Next.Y,WaterTint,2.4f);
                LastMain=Next;
            }
            float Junction=-80000.f;
            for(int32 I=0;I<6;++I) Junction=Terrain->MainRiverXAt(Terrain->TributaryYAt(Junction));
            FVector2D LastBranch=MapPosition(FVector(Junction,Terrain->TributaryYAt(Junction),0));
            for(int32 I=1;I<=110;++I)
            {
                const float X=FMath::Lerp(Junction,MapHalf,(float)I/110.f);
                const FVector2D Next=MapPosition(FVector(X,Terrain->TributaryYAt(X),0));
                DrawLine(LastBranch.X,LastBranch.Y,Next.X,Next.Y,WaterTint,2.f);
                LastBranch=Next;
            }
        }
        const FVector2D Districts[]={FVector2D(-300000,-210000),FVector2D(270000,-310000),
            FVector2D(-155000,290000),FVector2D(305000,210000),
            FVector2D(-330000,245000),FVector2D(125000,-95000)};
        for(int32 D=0;D<6;++D)
        {
            const FVector2D P=MapPosition(FVector(Districts[D].X,Districts[D].Y,0.f));
            DrawRect(FLinearColor(.50f,.54f,.59f),P.X-5,P.Y-5,10,10);
            if(D==2)DrawText(TEXT("GREENDALE"),FLinearColor(.76f,.55f,.95f),P.X+8.f,P.Y-7.f,GEngine->GetSmallFont(),.8f);
            if(D==3)DrawText(TEXT("RIVERDALE"),FLinearColor(.94f,.74f,.50f),P.X+8.f,P.Y-7.f,GEngine->GetSmallFont(),.8f);
        }
        TArray<AActor*> Markers;
        UGameplayStatics::GetAllActorsOfClass(this,ADZGarage::StaticClass(),Markers);
        for(AActor* Garage:Markers)
        {
            const FVector2D P=MapPosition(Garage->GetActorLocation());
            DrawRect(FLinearColor(.22f,.85f,.84f),P.X-3.5f,P.Y-3.5f,7,7);
        }
        Markers.Reset();
        UGameplayStatics::GetAllActorsOfClass(this,AHorrorSpawner::StaticClass(),Markers);
        for(AActor* Spawn:Markers)
        {
            const FVector2D P=MapPosition(Spawn->GetActorLocation());
            const AHorrorSpawner* Nest=Cast<AHorrorSpawner>(Spawn);
            if(Nest && Nest->bMegaNest)
                DrawRect(FLinearColor(.73f,.18f,.80f),P.X-6,P.Y-6,12,12);
            else
                DrawRect(FLinearColor(.84f,.17f,.12f),P.X-3,P.Y-3,6,6);
        }
        if(Mode->GetCore())
        {
            const FVector2D P=MapPosition(Mode->GetCore()->GetActorLocation());
            DrawRect(FLinearColor(.90f,.36f,.10f),P.X-6,P.Y-6,12,12);
        }
        const FVector2D Me=MapPosition(Player->GetActorLocation());
        DrawRect(FLinearColor(.96f,.96f,.60f),Me.X-5.5f,Me.Y-5.5f,11,11);
        DrawText(FString::Printf(TEXT("10 × 10 km  |  X: %.1f km  Y: %.1f km"),Player->GetActorLocation().X/100000.f,Player->GetActorLocation().Y/100000.f),White,MapX,MapY+Side+9,GEngine->GetSmallFont(),.92f);
        DrawText(TEXT("ŽLUTÁ: hráč   MODRÁ: řeky/moře   ČERVENÁ: hnízda   FIALOVÁ: mega hnízda   TYRKYS: garáže"),Muted,MapX,MapY+Side+27,GEngine->GetSmallFont(),.83f);
    }
    if (Player->GetMatureMessageSeconds()>0.f && !Player->GetMatureStoryMessage().IsEmpty())
    {
        DrawRect(FLinearColor(.015f,.035f,.040f,.92f),W*.12f,H*.75f,W*.76f,62.f);
        DrawText(Player->GetMatureStoryMessage(),White,W*.14f,H*.76f+9.f,GEngine->GetSmallFont(),1.08f);
    }
    if (!Vehicle)
    {
        DrawText(TEXT("WASD pohyb | C dveře/okna | Z prohledat | X vozidlo | E hák | V kamera"),Muted,W*.5f-330,H-55,GEngine->GetSmallFont(),.91f);
        DrawText(TEXT("LMB palba | R dobít | 1 pistole | 2 puška | M inventář | T věž | B barikáda"),Muted,W*.5f-310,H-32,GEngine->GetSmallFont(),.91f);
        if (Player->IsMaraNear())
            DrawText(TEXT("MARA (28): N rozhovor | F10 režim 18+ | O soukromé převléknutí | P intimní setkání"),White,W*.5f-370,H-86,GEngine->GetSmallFont(),.94f);
        if (Player->MatureStoryEnabled())
            DrawText(TEXT("VOLITELNÝ REŽIM 18+ | neexplicitní intimita / bez detailní anatomie"),Red,W-460,H-155,GEngine->GetSmallFont(),.94f);
    }
    if (Player->IsDead())
    {
        DrawRect(FLinearColor(.06f,0,0,.88f),W*.15f,H*.34f,W*.70f,H*.23f);
        DrawText(TEXT("ZEMŘELA JSI"),Red,W*.36f,H*.39f,GEngine->GetLargeFont(),1.7f);
        DrawText(TEXT("ENTER = znovu vstát  |  zničená hnízda se ukládají"),White,W*.28f,H*.49f,GEngine->GetMediumFont(),1.f);
    }
    else if (Mode->IsVictory())
    {
        DrawRect(FLinearColor(.02f,.08f,.025f,.9f),W*.11f,H*.29f,W*.78f,H*.34f);
        DrawText(TEXT("JÁDRO ZNIČENO"),FLinearColor(.25f,1,.3f),W*.26f,H*.39f,GEngine->GetLargeFont(),1.6f);
        DrawText(TEXT("ZÓNA JE OSVOBOZENA. DOKÁZALA JSI TO."),White,W*.26f,H*.50f,GEngine->GetMediumFont(),1.f);
    }
}
