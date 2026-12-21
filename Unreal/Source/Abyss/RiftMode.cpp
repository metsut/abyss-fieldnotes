#include "RiftMode.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "AbyssCharacter.h"
#include "EnemyCharacter.h"
#include "HealthComponent.h"
#include "ABoomerangP.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/ConfigCacheIni.h"

namespace RiftArt {
#include "Expedition.inl"
const FLinearColor Ice(.04f, .86f, 1.f), Gold(1,.65f,.24f), Red(1,.055f,.13f), Stone(.034f,.13f,.115f);
FVector Ray(double A){ return FVector(cos(A),sin(A),0); }
UMaterialInstanceDynamic* Shape(AActor* Owner,UStaticMesh* Mesh,UMaterialInterface* Material,FVector P,FVector Size,
           FLinearColor Color,FRotator R=FRotator::ZeroRotator){
    auto* Part=NewObject<UStaticMeshComponent>(Owner);
    Part->SetupAttachment(Owner->GetRootComponent());
    Part->SetStaticMesh(Mesh);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetRelativeLocationAndRotation(P,R);
    Part->SetRelativeScale3D(Size/100.);
    auto* Ink=UMaterialInstanceDynamic::Create(Material,Part);
    if(Ink){
        Ink->SetVectorParameterValue(TEXT("Color"),Color);
        Part->SetMaterial(0,Ink);
    }
    Part->RegisterComponent();
    return Ink;
}
void BuildSurface(UProceduralMeshComponent* Surface,UMaterialInterface* Paint,const FFacet* Data,int Count,bool DoubleSided,FLinearColor Tint){
    TMap<uint32,TArray<FVector>> Groups;
    for(int32 I=0;I<Count;++I){
        auto& V=Groups.FindOrAdd(Data[I].RGB);
        const double* P=Data[I].P;
        for(int J=0;J<9;J+=3) V.Emplace(P[J],P[J+1],P[J+2]);
    }
    int32 Slot=0;
    for(const auto& Pair:Groups){
        const auto& V=Pair.Value;
        TArray<int32> Indices;
        TArray<FVector> Normals;
        for(int I=0;I<V.Num();I+=3){
            FVector N=FVector::CrossProduct(V[I+1]-V[I],V[I+2]-V[I]).GetSafeNormal();
            Indices.Add(I); Indices.Add(I+2); Indices.Add(I+1);
            Normals.Add(N); Normals.Add(N); Normals.Add(N);
        }
        TMap<FVector,FVector> Average;
        for(int I=0;I<V.Num();I++) Average.FindOrAdd(V[I],FVector::ZeroVector)+=Normals[I];
        for(int I=0;I<V.Num();I++) Normals[I]=(Normals[I]*.42+Average[V[I]].GetSafeNormal()*.58).GetSafeNormal();
        if(DoubleSided){
            int Original=Indices.Num();
            for(int I=0;I<Original;I+=3){
                int A=Indices[I],B=Indices[I+1],C2=Indices[I+2];
                Indices.Add(A);Indices.Add(C2);Indices.Add(B);
            }
        }
        Surface->CreateMeshSection(Slot,V,Indices,Normals,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        auto* Mat=UMaterialInstanceDynamic::Create(Paint,Surface);
        const uint32 C=Pair.Key;
        Mat->SetVectorParameterValue(TEXT("Color"),Tint*FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)));
        Surface->SetMaterial(Slot++,Mat);
    }
}

template<SIZE_T N>
void LandscapePiece(AActor* Owner, UMaterialInterface* Paint,const FFacet (&Data)[N],FVector Location=FVector::ZeroVector,double Angle=0,FLinearColor Tint=FLinearColor::White){
    auto* Surface=NewObject<UProceduralMeshComponent>(Owner);
    Surface->SetupAttachment(Owner->GetRootComponent());
    Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Surface->SetRelativeLocation(Location);
    Surface->SetRelativeRotation(FRotator(0,Angle,0));
    Surface->SetRelativeScale3D(FVector(5));
    Surface->RegisterComponent();
    BuildSurface(Surface,Paint,Data,int(N),true,Tint);
}
void Glow(AActor* Owner,FVector P,FLinearColor C,float Power,float Radius){
    auto* L=NewObject<UPointLightComponent>(Owner);
    L->SetupAttachment(Owner->GetRootComponent());
    L->SetRelativeLocation(P);
    L->SetLightColor(C);
    L->SetIntensity(Power);
    L->SetAttenuationRadius(Radius);
    L->SetCastShadows(false);
    L->RegisterComponent();
}
}
using namespace RiftArt;

ARiftMode::ARiftMode(){
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    DefaultPawnClass=AAbyssCharacter::StaticClass();
    HUDClass=ARiftHUD::StaticClass();

    static ConstructorHelpers::FObjectFinder<UStaticMesh> D(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> M(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    DiscMesh=D.Object; Paint=M.Object;
}
void ARiftMode::BuildArena(){
    auto* Base=GetWorld()->SpawnActor<AActor>();
    Island=Base;
    auto* Root=NewObject<USceneComponent>(Base);
    Base->SetRootComponent(Root);
    Root->RegisterComponent();
    auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->SetActorRotation(FRotator(-55,35,0));
    Sun->GetLightComponent()->SetIntensity(5);
    Sun->GetLightComponent()->SetLightColor(FLinearColor(1,.96,.88));
    auto* Atmos=NewObject<USkyAtmosphereComponent>(Base);
    Atmos->SetupAttachment(Root); Atmos->RegisterComponent();
    if(auto* DirLight=Cast<UDirectionalLightComponent>(Sun->GetLightComponent())) DirLight->SetAtmosphereSunLight(true);
    auto* Fill=NewObject<USkyLightComponent>(Base);
    Fill->SetupAttachment(Root); Fill->SetMobility(EComponentMobility::Movable); Fill->RegisterComponent();
    Fill->RecaptureSky();
    GroundPaint=Shape(Base,DiscMesh,Paint,{0,0,-15},{16800,16800,30},FLinearColor(.35,.52,.21));
    Shape(Base,DiscMesh,Paint,{0,0,-2450},{30000,30000,50},FLinearColor(.39,.65,.7));
    auto* Fog=NewObject<UExponentialHeightFogComponent>(Base);
    Fog->SetupAttachment(Root); Fog->RegisterComponent();
    Fog->SetFogDensity(.012f); Fog->SetStartDistance(550.f);
    
    auto* Background=GetWorld()->SpawnActor<AActor>();
    Scenery=Background;
    auto* Pivot=NewObject<USceneComponent>(Background);
    Background->SetRootComponent(Pivot); Pivot->RegisterComponent();
    LandscapePiece(Background,Paint,Grove1);
}
FVector ARiftMode::Constrain(FVector Q,double Padding)const{
    for(int Pass=0;Pass<4;Pass++){
        Q=Q.GetClampedToMaxSize2D(8000);
        bool Changed=false;
        for(auto& T:GroveTrunks[ThemeIndex-1]){
            FVector Delta(Q.X-T[0],Q.Y-T[1],0);
            double Radius=T[2]+Padding;
            if(Delta.SizeSquared()>=Radius*Radius)continue;
            Q=FVector(T[0],T[1],Q.Z)+(Delta.IsNearlyZero()?FVector::ForwardVector:Delta.GetSafeNormal())*(Radius+.05);
            Changed=true;
        }
        if(!Changed)break;
    }
    return Q;
}
void ARiftMode::Decorate(AActor* Unit,bool bHero,bool bBoss){
    if(bHero){
        const FVector Center[]={{0,0,66},{0,-16,112},{0,16,112},{0,-9,65},{0,9,65}};
        TArray<FFacet> Parts[5];
        for(int I=0;I<int(UE_ARRAY_COUNT(ExplorerData));I++){
            int J=0;
            if((I>=388&&I<924)||(I>=6450&&I<6926)) J=1;
            else if((I>=1284&&I<1820)||(I>=7434&&I<7910)||I>=16690) J=2;
            else if(I<388) J=3;
            else if(I>=924&&I<1284) J=4;
            FFacet Face=ExplorerData[I];
            for(int K=0;K<9;K++) Face.P[K]-=Center[J][K%3];
            Parts[J].Add(Face);
        }
        for(int J=0;J<5;J++){
            auto* Part=NewObject<UProceduralMeshComponent>(Unit);
            Part->SetupAttachment(Unit->GetRootComponent());
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetRelativeLocation(FVector(0,0,-98)+Center[J]*1.12);
            Part->SetRelativeScale3D(FVector(1.12));
            Part->RegisterComponent();
            BuildSurface(Part,Paint,Parts[J].GetData(),Parts[J].Num(),false,FLinearColor::White);
            Rig.Add(Part);
        }
        return;
    }
    auto* Surface=NewObject<UProceduralMeshComponent>(Unit);
    Surface->SetupAttachment(Unit->GetRootComponent());
    Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Surface->SetRelativeLocation(FVector(0,0,-98));
    Surface->SetRelativeScale3D(FVector(bHero?1.12:1.36));
    Surface->RegisterComponent();
    const FFacet* Data=bHero?ExplorerData:(bBoss?ElderData:WardenData);
    int32 Count=bHero?UE_ARRAY_COUNT(ExplorerData):(bBoss?UE_ARRAY_COUNT(ElderData):UE_ARRAY_COUNT(WardenData));
    int Kind=CastChecked<AEnemyCharacter>(Unit)->ArenaKind;
    if(Kind==1){Data=MothData;Count=UE_ARRAY_COUNT(MothData);}
    if(Kind==2){Data=CrabData;Count=UE_ARRAY_COUNT(CrabData);}
    BuildSurface(Surface,Paint,Data,Count,false,FLinearColor::White);
}
void ARiftMode::BeginPlay(){
    Super::BeginPlay();
    GConfig->GetInt(TEXT("Rift"),TEXT("Difficulty"),Difficulty,GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Rift"),TEXT("Hints"),bHints,GGameUserSettingsIni);
    Difficulty=FMath::Clamp(Difficulty,0,2);
    Quality=FMath::Clamp(GEngine->GetGameUserSettings()->GetOverallScalabilityLevel(),0,3);
    BuildArena();
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(!PC) return;
    Hero=Cast<AAbyssCharacter>(PC->GetPawn());
    if(!Hero){
        Hero=GetWorld()->SpawnActor<AAbyssCharacter>(FVector(0,0,100),FRotator::ZeroRotator);
        if(!Hero) return;
        PC->Possess(Hero);
    }
    Hero->GetCharacterMovement()->DisableMovement();
    Hero->SetActorLocation({0,0,100});
    Life=NewObject<UHealthComponent>(Hero);
    Life->RegisterComponent();
    Decorate(Hero,true,false);
    Eye=GetWorld()->SpawnActor<ACameraActor>(FVector(-1300,0,4600),FRotator(-74.22,0,0));
    Eye->GetCameraComponent()->bConstrainAspectRatio=false;
    PC->bAutoManageActiveCameraTarget=false;
    PC->SetViewTarget(Eye);
    PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    PC->bShowMouseCursor=true;
}
void ARiftMode::SaveOptions(){
    GConfig->SetInt(TEXT("Rift"),TEXT("Difficulty"),Difficulty,GGameUserSettingsIni);
    GConfig->SetBool(TEXT("Rift"),TEXT("Hints"),bHints,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
void ARiftMode::SwitchScreen(ERiftScreen Next){
    Screen=Next; bSettings=false;
    if(auto* PC=GetWorld()->GetFirstPlayerController()){
        PC->bShowMouseCursor=Next!=ERiftScreen::Fight;
        if(Next==ERiftScreen::Fight) PC->SetInputMode(FInputModeGameOnly());
        else PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    }
    Hero->SetActorHiddenInGame(bFirst && Next!=ERiftScreen::Title);
    if(Next==ERiftScreen::Title){
        for(auto Part:Rig)Part->SetRelativeRotation(FRotator::ZeroRotator);
        for(auto R:Relics) if(R.IsValid()) R->Destroy();
        Relics.Reset();
        for(auto E:Mob) if(E.IsValid()) E->Destroy();
        for(auto B:Blades) if(B.IsValid()) B->Destroy();
        Mob.Reset(); Ranks.Reset(); Alive.Reset(); Blades.Reset();
    }
    for(auto B:Blades) if(B.IsValid()) B->SetActorTickEnabled(Next==ERiftScreen::Fight);
}
void ARiftMode::StartRun(){
    if(!Hero) return;
    for(auto E:Mob) if(E.IsValid()) E->Destroy();
    for(auto B:Blades) if(B.IsValid()) B->Destroy();
    Mob.Reset(); Ranks.Reset(); Alive.Reset(); Blades.Reset();
    Life->DestroyComponent();
    Life=NewObject<UHealthComponent>(Hero);
    Life->RegisterComponent();
    Hero->SetActorLocation({0,0,100});
    Pack=Hero->FindComponentByClass<UInventoryComponent>();
    if(!Pack) { Pack=NewObject<UInventoryComponent>(Hero); Pack->RegisterComponent(); }
    for(int i=0;i<Pack->GetItems().Num();i++){
        auto Stack=Pack->GetItemAt(i);
        if(Stack.IsValid() && Definitions.Contains(Stack.ItemDefinition)) Pack->RemoveItemByIndex(i,Stack.Quantity);
    }
    Definitions.Reset();
    const TCHAR* Labels[]={TEXT("Клык рассвета"),TEXT("Перо ветра"),TEXT("Око глубин"),TEXT("Сердце мха"),TEXT("Щиток лунника"),TEXT("Часы прилива"),TEXT("Магнит искателя"),TEXT("Шёлк ветра"),TEXT("Лезвие эха")};
    const TCHAR* Effects[]={TEXT("Сила"),TEXT("Ловкость"),TEXT("Интеллект и броня"),TEXT("Лечение ×3"),TEXT("Броня"),TEXT("Восстановление ×0,4%"),TEXT("Подбор ×5 см"),TEXT("Скорость ×0,2%"),TEXT("Дальность ×1,25 см")};
    for(int i=0;i<45;i++){
        auto* Def=NewObject<UItemDefinition>(this);
        Def->ItemId=FName(*FString::Printf(TEXT("Rift_%d"),i));
        Def->DisplayName=FText::FromString(Labels[i%9]);
        Def->Description=FText::FromString(FString::Printf(TEXT("%s +%d"),Effects[i%9],2+i/9));
        Def->MaxStackSize=6;
        Definitions.Add(Def);
    }
    PickupPose=0; Haste=Magnet=Boots=Reach=Dexterity=0; SeedCD=0;
    Remaining={2,3,4,5}; DepthIndex=0; Wave=Power=Intellect=Armor=0; Fan=Shot=Hurt=Pulse=Delay=ViewYaw=0; ViewPitch=-9;
    SwitchScreen(ERiftScreen::Fight);
    SpawnWave();
}
void ARiftMode::SpawnWave(){
    ++Wave;
    UntilWave=60;
    if(Wave==1){
        Mark.Reset(); Fuse=FlashTime=Accumulated=0;
        ++DepthIndex; Goal=FMath::RandRange(2,4); Cleared=0; bGateOpen=false; Phase=Stride=0;
        ThemeIndex=1;
        if(!Remaining.IsEmpty() && DepthIndex>1){
            int32 Pick=FMath::RandRange(0,Remaining.Num()-1);
            ThemeIndex=Remaining[Pick]; Remaining.RemoveAtSwap(Pick);
        }
        const int Stage=ThemeIndex;
        Hero->SetActorLocation(FVector(0,0,100));
        for(auto E:Mob) if(E.IsValid()) E->Destroy();
        Mob.Reset(); Ranks.Reset(); Alive.Reset();
        Life->Heal(20);
        for(auto B:Blades) if(B.IsValid()) B->Destroy();
        Blades.Reset();
        
        if(Scenery.IsValid()) Scenery->Destroy();
        auto* SetPiece=GetWorld()->SpawnActor<AActor>();
        Scenery=SetPiece;
        auto* Pivot=NewObject<USceneComponent>(SetPiece);
        SetPiece->SetRootComponent(Pivot); Pivot->RegisterComponent();
        switch(Stage){
            case 1: LandscapePiece(SetPiece,Paint,Grove1); break;
            case 2: LandscapePiece(SetPiece,Paint,Grove2); break;
            case 3: LandscapePiece(SetPiece,Paint,Grove3); break;
            case 4: LandscapePiece(SetPiece,Paint,Grove4); break;
            case 5: LandscapePiece(SetPiece,Paint,Grove5); break;
        }
        FLinearColor Tints[]={FLinearColor(.34,.48,.12),FLinearColor(.57,.34,.1),FLinearColor(.2,.35,.27),FLinearColor(.1,.42,.4),FLinearColor(.4,.16,.22)};
        if(GroundPaint) GroundPaint->SetVectorParameterValue(TEXT("Color"),Tints[Stage-1]);
        for(auto R:Relics) if(R.IsValid()) R->Destroy();
        Relics.Reset();
        const double GateAngle=FMath::FRandRange(0,6.283f);
        ExitPoint=Constrain(Ray(GateAngle)*7400,290);
        FVector EntryPos=Ray(GateAngle+PI+FMath::FRandRange(-.4f,.4f))*4800+FVector(0,0,100);
        EntryPos=Constrain(EntryPos); Hero->SetActorLocation(EntryPos);
        ViewYaw=(ExitPoint-EntryPos).Rotation().Yaw;


        const float Offset=FMath::FRandRange(0,6.28f);
        const FLinearColor Colors[]={Gold,Ice,FLinearColor(.74,.25,1),Red,{.3,.5,1},{1,.75,.2},{.2,1,.4},{.6,1,.95},{1,.45,.2}};
        for(int i=0;i<36;i++){
            auto* Drop=GetWorld()->SpawnActor<AActor>();
            auto* Root=NewObject<USceneComponent>(Drop);
            Drop->SetRootComponent(Root); Root->RegisterComponent();
            FVector Spot=Ray(Offset+i*PI/18+FMath::FRandRange(0,.074f))*(950+1750*(i%4)+FMath::FRandRange(0,1325));
            if(FVector::Dist2D(Spot,ExitPoint)<175) Spot*=.83;
            Drop->SetActorLocation(Constrain(Spot,60)+FVector(0,0,45));
            LandscapePiece(Drop,Paint,Grove6,FVector::ZeroVector,0,Colors[i%9]);
            Glow(Drop,{0,0,10},Colors[i%9],2100,175);
            Relics.Add(Drop);
        }
    }
    const int Count=4+Difficulty+(DepthIndex-1)/2+FMath::Min(4,Wave/2);
    while(Mob.Num()+Count>32){
        if(Mob[0].IsValid()) Mob[0]->Destroy();
        Alive.Remove(Ranks[0]); Ranks.RemoveAt(0); Mob.RemoveAt(0);
    }
    const double Angle=FMath::FRandRange(0,6.283f);
    for(int i=0;i<Count;i++){
        FVector OffsetFromPlayer=Ray(i*2*PI/Count+Angle)*FMath::FRandRange(1075,2325);
        FVector Location=Hero->GetActorLocation()+OffsetFromPlayer;
        if(Location.Size2D()>7900) Location=Hero->GetActorLocation()-OffsetFromPlayer;
        FTransform T(Constrain(Location.GetClampedToMaxSize2D(7950)));
        auto* E=GetWorld()->SpawnActorDeferred<AEnemyCharacter>(AEnemyCharacter::StaticClass(),T,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!E) continue;
        E->bArenaControlled=true;
        E->AutoPossessAI=EAutoPossessAI::Disabled;
        E->FinishSpawning(T);
        E->GetCharacterMovement()->DisableMovement();
        E->ArenaRank=Wave-1; E->ArenaKind=i?(i+DepthIndex+Wave)%3:0;
        E->ApplyWaveBuff((.87f+.22f*Difficulty+.25f*(DepthIndex-1))*(1+.2f*E->ArenaRank)*(E->ArenaKind==1?.72f:E->ArenaKind==2?1.36f:1.f));
        E->SetActorScale3D(FVector(1));
        if(i==0) E->MakeElite();
        Decorate(E,false,i==0);
        Mob.Add(E); Ranks.Add(Wave); if(!bGateOpen) ++Alive.FindOrAdd(Wave);
    }
}
void ARiftMode::RegisterHit(AActor* Damaged,float Amount,const UDamageType* Kind,AController* InstigatorController,AActor* Source){
    if(Mark.Get()==Damaged && Fuse>0 && Amount>0) Accumulated+=Amount*.5f;
}
void ARiftMode::Tick(float Dt){
    Super::Tick(Dt);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(!IsValid(Hero) || !PC || !IsValid(Eye)) return;
    int32 W,H; PC->GetViewportSize(W,H);
    if(W>0 && H>0) Eye->GetCameraComponent()->SetFieldOfView(
        FMath::RadiansToDegrees(2.f*FMath::Atan(.42f*FMath::Max(1.f,float(W)/H))));
    if(Screen==ERiftScreen::Pack){
        if(PC->WasInputKeyJustPressed(EKeys::Left)) PackPage=FMath::Max(1,PackPage-1);
        if(PC->WasInputKeyJustPressed(EKeys::Right)) PackPage=FMath::Min(DepthIndex,PackPage+1);
        if(PC->WasInputKeyJustPressed(EKeys::I)||PC->WasInputKeyJustPressed(EKeys::Escape)||PC->WasInputKeyJustPressed(EKeys::P)) SwitchScreen(ReturnTo);
        return;
    }
    if(Screen!=ERiftScreen::Title && !bSettings && PC->WasInputKeyJustPressed(EKeys::I)){
        PackPage=DepthIndex; ReturnTo=Screen; SwitchScreen(ERiftScreen::Pack); return;
    }
    if(PC->WasInputKeyJustPressed(EKeys::P) || PC->WasInputKeyJustPressed(EKeys::Escape)){
        if(bSettings) bSettings=false;
        else if(Screen==ERiftScreen::Fight) SwitchScreen(ERiftScreen::Pause);
        else if(Screen==ERiftScreen::Pause) SwitchScreen(ERiftScreen::Fight);
    }
    if(Screen==ERiftScreen::Title){
        Hero->SetActorLocation(FVector(0,0,100));
        Hero->SetActorRotation(FRotator(0,162,0));
        Eye->SetActorLocationAndRotation(FVector(-290,-86,165),FRotator(-13,0,0));
    }else{
        Eye->GetCameraComponent()->SetFieldOfView(88);
    }
    if(Screen!=ERiftScreen::Fight) return;
    UntilWave-=Dt;
    Dt=FMath::Min(Dt,.05f);
    Shot-=Dt; Hurt-=Dt; Pulse-=Dt*SkillRate(); PickupPose-=Dt;
    auto Down=[PC](FKey Key){return PC->IsInputKeyDown(Key)?1.:0.;};
    float DX=0,DY=0; PC->GetInputMouseDelta(DX,DY);
    ViewYaw+=DX*.18f+Dt*145*(Down(EKeys::Right)-Down(EKeys::Left));
    ViewPitch=FMath::Clamp(ViewPitch+DY*.15f,-28.f,19.f);
    if(PC->WasInputKeyJustPressed(EKeys::V)){ bFirst=!bFirst; Hero->SetActorHiddenInGame(bFirst); }
    FVector Aim=Ray(FMath::DegreesToRadians(ViewYaw)), Side(-Aim.Y,Aim.X,0);
    FVector Move=Aim*(Down(EKeys::W)-Down(EKeys::S))+Side*(Down(EKeys::D)-Down(EKeys::A));
    FVector P=(Hero->GetActorLocation()+Move.GetSafeNormal()*Dt*Pace()*(Down(EKeys::LeftShift)?720:500)).GetClampedToMaxSize2D(8000);
    P=Constrain(P); Hero->SetActorLocationAndRotation(P,Aim.Rotation());
    FVector Cam=bFirst?P+FVector(0,0,58):P-Aim*435+Side*72+FVector(0,0,146);
    if(!bFirst && Cam.Size2D()>8070){
        Cam=P-Aim*140+Side*44+FVector(0,0,124);
    }
    bool NearTree=false;
    if(!bFirst){
        FVector Arm=Cam-P; Arm.Z=0;
        double Len=Arm.Size(); FVector Axis=Arm.GetSafeNormal();
        for(auto& Tree:GroveTrunks[ThemeIndex-1]){
            FVector D(Tree[0]-P.X,Tree[1]-P.Y,0);
            double Along=D|Axis, Gap=Tree[2]*Tree[2]-D.SizeSquared()+Along*Along;
            if(Along>0&&Gap>0) Len=FMath::Min(Len,Along-FMath::Sqrt(Gap)-10.);
        }
        NearTree=Len<150;
        Cam=P+FVector(0,0,58)+(NearTree?FVector::ZeroVector:Axis*Len+FVector(0,0,Len*.2));
    }
    Hero->SetActorHiddenInGame(bFirst||NearTree);
    Eye->SetActorLocationAndRotation(Cam,FRotator(ViewPitch,ViewYaw,0));
    const int Stage=DepthIndex;
    if(bGateOpen && PC->WasInputKeyJustPressed(EKeys::E) && FVector::Dist2D(P,ExitPoint)<165){
        if(DepthIndex>=5) SwitchScreen(ERiftScreen::Won);
        else { Wave=0; SpawnWave(); }
        return;
    }
    for(int i=0;i<Relics.Num();i++){
        auto* R=Relics[i].Get();
        if(!R) continue;
        R->AddActorWorldRotation(FRotator(0,Dt*77,0));
        if(FVector::Dist2D(P,R->GetActorLocation())<=115+Magnet*5){
            if(!Pack->AddItem(FItemStack(Definitions[(Stage-1)*9+i%9].Get(),1))) continue;
            if(i%9==0) Power+=1+Stage;
            else if(i%9==1) Dexterity+=1+Stage;
            else if(i%9==2){ Intellect+=1+Stage; Armor+=1+Stage; }
            else if(i%9==3) Life->Heal(3*(1+Stage));
            else if(i%9==4) Armor+=1+Stage;
            else if(i%9==5) Haste+=1+Stage;
            else if(i%9==6) Magnet+=1+Stage;
            else if(i%9==7) Boots+=1+Stage;
            else Reach+=1+Stage;
            PickupPose=.32f;
            R->Destroy();
        }
    }
    Fan-=Dt*SkillRate(); SeedCD-=Dt*SkillRate(); FlashTime-=Dt;
    if(SeedCD<=0 && PC->WasInputKeyJustPressed(EKeys::R)){
        double Best=.9; AEnemyCharacter* Target=nullptr;
        for(auto Ref:Mob) if(auto* Candidate=Ref.Get()){
            FVector D=Candidate->GetActorLocation()-P;
            double Score=FVector::DotProduct(D.GetSafeNormal2D(),Aim);
            if(D.Size2D()<=2500 && Score>Best){ Best=Score;Target=Candidate; }
        }
        if(Target){
            Mark=Target;MarkPos=Target->GetActorLocation();
            Accumulated=0;Fuse=5;SeedCD=8;
            UGameplayStatics::ApplyDamage(Target,SpellDamage(20),PC,Hero,UDamageType::StaticClass());
            if(Mark.IsValid()) Target->OnTakeAnyDamage.AddUniqueDynamic(this,&ARiftMode::RegisterHit);
        }
    }
    auto Throw=[&](FVector Direction,float Damage,FLinearColor C){
        auto* Blade=GetWorld()->SpawnActor<AABoomerangP>(P,Direction.Rotation());
        if(!Blade) return;
        Blade->InitBoomerang(Hero,Direction,Damage,2450,3150);
        LandscapePiece(Blade,Paint,Grove7,FVector::ZeroVector,0,C);
        Glow(Blade,{0,0,0},C,3000,245);
        Blades.Add(Blade);
    };
    bool Strike=(Down(EKeys::LeftMouseButton)||Down(EKeys::F)) && Shot<=0;
    if(Strike) Shot=SwingInterval();
    if(Fan<=0 && PC->WasInputKeyJustPressed(EKeys::Q)){
        for(int i=-2;i<=2;i++) Throw(Aim.RotateAngleAxis(i*15,FVector::UpVector),ThrowDamage(),Ice);
        Fan=8;
    }
    Blades.RemoveAll([](const auto& B){return !B.IsValid();});
    bool Burst=Pulse<=0 && PC->WasInputKeyJustPressed(EKeys::SpaceBar);
    if(Burst){Pulse=5; ConeYaw=ViewYaw;}
    for(auto Ref:Mob){
        auto* E=Ref.Get();
        if(!E) continue;
        FVector Q=E->GetActorLocation();
        FVector Dir=(P-Q).GetSafeNormal2D();
        double Dist=FVector::Dist2D(P,Q);
        E->SetActorRotation(Dir.Rotation());
        if(Strike && Dist<=315+Reach*1.25 && (Dist<=80 || FVector::DotProduct(Aim,-Dir)>.37)){
            E->SetActorLocation(Constrain(Q-Dir*45));
            UGameplayStatics::ApplyDamage(E,BladeDamage(),PC,Hero,UDamageType::StaticClass());
            if(!Ref.IsValid()) continue;
        }
        if(Burst && Dist<=800 && FVector::DotProduct(Aim,-Dir)>=.7071){
            E->SetActorLocation(Constrain(Q-Dir*450));
            UGameplayStatics::ApplyDamage(E,SpellDamage(90),PC,Hero,UDamageType::StaticClass());
            continue;
        }
        if(Dist>96){
            FVector Push=FVector::ZeroVector;
            for(auto Other:Mob) if(Other.IsValid() && Other.Get()!=E){
                FVector Diff=Q-Other->GetActorLocation();
                if(Diff.Size2D()<122) Push+=Diff.GetSafeNormal2D()*180;
            }
            E->SetActorLocation(Constrain(Q+(Dir*FMath::Min(435.f,(125+28*Difficulty+12*Stage)*(1+.08f*E->ArenaRank)*(E->ArenaKind==1?1.36f:E->ArenaKind==2?.72f:1.f))+Push)*Dt));
        }
        if(Dist<135 && Hurt<=0){
            Hurt=.78f;
            UGameplayStatics::ApplyDamage(Hero,(6+Difficulty*3+Stage)*(1+.12*E->ArenaRank)*(E->GetActorScale3D().X>1.24?1.4:E->ArenaKind==1?.7:E->ArenaKind==2?1.22:1.)*100/(100+Armor),nullptr,E,UDamageType::StaticClass());
        }
    }
    if(Fuse>0){
        if(Mark.IsValid()) MarkPos=Mark->GetActorLocation();
        Fuse-=Dt;
        if(!Mark.IsValid() || Fuse<=0){
            AEnemyCharacter* Target=Mark.Get();
            Fuse=0; FlashTime=.42f; Mark.Reset();
            if(Target){
                Target->OnTakeAnyDamage.RemoveDynamic(this,&ARiftMode::RegisterHit);
                UGameplayStatics::ApplyDamage(Target,SpellDamage(100)+Accumulated,PC,Hero,UDamageType::StaticClass());
            }
            for(auto Ref:Mob) if(auto* Nearby=Ref.Get()){
                if(Nearby!=Target && FVector::Dist2D(MarkPos,Nearby->GetActorLocation())<=600)
                    UGameplayStatics::ApplyDamage(Nearby,SpellDamage(45),PC,Hero,UDamageType::StaticClass());
            }
            Accumulated=0;
        }
    }
    for(int32 I=Mob.Num()-1;I>=0;--I){
        if(Mob[I].IsValid())continue;
        int32 Rank=Ranks[I];
        Ranks.RemoveAt(I); Mob.RemoveAt(I);
        if(bGateOpen)continue;
        int32* Left=Alive.Find(Rank);
        if(!Left || --(*Left)>0)continue;
        Alive.Remove(Rank);
        if(++Cleared<Goal || !Scenery.IsValid())continue;
        bGateOpen=true;
        double Angle=FMath::Atan2(-P.Y,-P.X);
        for(int Trial=0;Trial<60;Trial++){
            const double A=FMath::FRandRange(0,6.283f);
            if(FVector::Dist2D(P,Ray(A)*7400)>6600){Angle=A;break;}
        }
        ExitPoint=Constrain(Ray(Angle)*7400,290);
        LandscapePiece(Scenery.Get(),Paint,Grove0,ExitPoint,FMath::RadiansToDegrees(Angle));
        Glow(Scenery.Get(),ExitPoint+FVector(0,0,115),FLinearColor::White,9800,380);
    }
    if(Rig.Num()==5){
        double Time=GetWorld()->GetTimeSeconds();
        bool Sprint=Down(EKeys::LeftShift)&&!Move.IsNearlyZero();
        Stride=FMath::FInterpTo(Stride,Move.IsNearlyZero()?0.f:Sprint?1.f:.65f,Dt,12.f);
        Phase+=14.f*Stride*Dt;
        double Step=FMath::Sin(Phase)*Stride*32.;
        auto Gesture=[](double Left,double Duration){return Left>0&&Left<Duration?FMath::Sin(PI*Left/Duration):0.;};
        double Swing=Gesture(Shot-SwingInterval()+.26,.26);
        double Cone=Gesture(Pulse-4.45,.55), Pick=Gesture(PickupPose,.32);
        Rig[0]->SetRelativeRotation(FRotator(FMath::Sin(Time*2.7)*1.3-(Sprint?7:0)-12*Pick+10*Gesture(Hurt-.5,.28),-28*Swing+Step*.18,Move.Y*2.));
        Rig[1]->SetRelativeRotation(FRotator(-Step+85*Cone+120*Gesture(SeedCD-7.34,.66)+94*Gesture(Fan-7.54,.46)+43*Pick,0,9*Cone));
        Rig[2]->SetRelativeRotation(FRotator(Step+95*Swing+58*Cone,-63*Swing,-12*Cone));
        Rig[3]->SetRelativeRotation(FRotator(Step,0,0));
        Rig[4]->SetRelativeRotation(FRotator(-Step,0,0));
    }
    if(Life->IsDead()) SwitchScreen(ERiftScreen::Lost);
    else if(UntilWave<=0) SpawnWave();
}

void ARiftHUD::DrawHUD(){
    Super::DrawHUD();
    auto* M=GetWorld()->GetAuthGameMode<ARiftMode>();
    if(!M || !Canvas || !M->Life) return;
    float S=FMath::Min(Canvas->SizeX/1200.f,Canvas->SizeY/750.f);
    if(S<=0) return;
    float X=Canvas->SizeX*.5f-600*S,Y=Canvas->SizeY*.5f-375*S;
    const FLinearColor Ink(.013,.052,.054,.95), White(1,.89,.67);
    auto Rect=[&](float A,float B,float W,float H,FLinearColor C){
        DrawRect(C,X+A*S,Y+B*S,W*S,H*S);
    };
    auto Label=[&](FString T,float A,float B,float K,FLinearColor C){
        DrawText(T,C,X+A*S,Y+B*S,GEngine->GetLargeFont(),K*S);
    };
    if(M->Screen==ERiftScreen::Pack && M->Pack){
        Rect(25,27,1150,695,Ink);
        Label(TEXT("ДНЕВНИК  /  ИНВЕНТАРЬ"),62,54,1.3,Gold);
        Label(TEXT("I    Закрыть"),970,61,.8,White);
        Label(TEXT("ХАРАКТЕРИСТИКИ"),62,126,.86,Gold);
        Label(FString::Printf(TEXT("Здоровье    %.0f / %.0f"),M->Life->GetCurrentHealth(),M->Life->GetMaxHealth()),62,173,.76,White);
        Label(FString::Printf(TEXT("Сила   %d     Клинок +%d%%"),M->Power,M->Power),62,211,.76,Gold);
        Label(FString::Printf(TEXT("Ловкость   %d     Бумеранг +%d%%"),M->Dexterity,M->Dexterity),62,249,.76,Ice);
        Label(FString::Printf(TEXT("Скорость атак +%.1f%%     Бег +%.1f%%"),.4*M->Dexterity,.2*(M->Dexterity+M->Boots)),62,278,.65,White);
        Label(FString::Printf(TEXT("Интеллект   %d    Конус и семя +%d%%"),M->Intellect,M->Intellect),62,317,.75,FLinearColor(.85,.63,1));
        Label(FString::Printf(TEXT("Броня   %d    Снижение урона %.2f%%"),M->Armor,100.*M->Armor/(100+M->Armor)),62,354,.72,White);
        Label(TEXT("УРОН   /   БАЗА → ИТОГО"),62,406,.82,Gold);
        Label(FString::Printf(TEXT("Клинок   65 → %.2f  /  %.2f с"),M->BladeDamage(),M->SwingInterval()),62,453,.73,White);
        Label(FString::Printf(TEXT("Q   Бумеранг    47 → %.2f за снаряд"),M->ThrowDamage()),62,487,.73,Ice);
        Label(FString::Printf(TEXT("Пробел   Конус    90 → %.2f"),M->SpellDamage(90)),62,521,.73,White);
        Label(FString::Printf(TEXT("R   Семя порчи    20 → %.2f"),M->SpellDamage(20)),62,555,.73,White);
        Label(FString::Printf(TEXT("Взрыв   %.2f + %.2f    Рядом   %.2f"),M->SpellDamage(100),M->Accumulated,M->SpellDamage(45)),62,589,.72,White);
        Label(TEXT("Взрыв копит 50% урона после метки."),62,638,.68,Gold);
        int Line=0,Total=0;
        for(const auto& Stack:M->Pack->GetItems()){
            if(!Stack.IsValid()) continue;
            int Id=M->Definitions.IndexOfByKey(Stack.ItemDefinition);
            if(Id==INDEX_NONE)continue;
            Total+=Stack.Quantity; if(1+Id/9!=M->PackPage)continue;
            const TCHAR* Types[]={TEXT("силы"),TEXT("ловкости"),TEXT("инт. и брони"),TEXT("×3 HP"),TEXT("брони"),TEXT("×0,4% откат"),TEXT("×5 см подбора"),TEXT("×0,2% бега"),TEXT("×1,25 см удара")};
            Label(FString::Printf(TEXT("%d   %s   ×%d    +%d %s"),1+Id/9,*Stack.ItemDefinition->DisplayName.ToString(),Stack.Quantity,Stack.Quantity*(2+Id/9),Types[Id%9]),605,178+Line*31,.66,Id%9==0?Gold:Id%9==1?Ice:FLinearColor(.85,.63,1));
            Line++;
        }
        Label(FString::Printf(TEXT("АРТЕФАКТЫ    %d / 180"),Total),605,126,.86,Gold);
        Label(FString::Printf(TEXT("←   Слой %d   →"),M->PackPage),880,126,.76,White);
        Label(FString::Printf(TEXT("Подбор %.2f м     Клинок %.2f м"),1.15+.05*M->Magnet,3.15+.0125*M->Reach),605,482,.7,White);
        Label(FString::Printf(TEXT("Откат Q и R %.2f с     Конус %.2f с"),8./M->SkillRate(),5./M->SkillRate()),605,516,.7,White);
        if(!Line) Label(TEXT("Подойдите к кристаллу для подбора."),605,190,.73,White);
        Label(TEXT("Слой   /   Название и количество   /   Бонус"),605,666,.64,White);
        return;
    }
    if(M->Screen==ERiftScreen::Fight){
        Rect(25,25,490,139,Ink);
        Label(FString::Printf(TEXT("СЛОЙ  %d / 5      ВОЛНА  %d"),M->DepthIndex,M->Wave),42,32,.84f,White);
        Rect(42,65,260,6,Stone);
        Rect(42,65,260*M->Life->GetHealthPercent(),6,Ice);
        Label(FString::Printf(TEXT("Сила %d    Ловк. %d    Инт. %d     I   Инвентарь"),M->Power,M->Dexterity,M->Intellect),42,79,.73f,White);
        int32 Left=0;
        for(auto R:M->Relics) if(R.IsValid()) Left++;
        FString Next=FString::Printf(TEXT("Волна через %d с    Артефакты %d/36"),FMath::CeilToInt(M->UntilWave),36-Left);
        if(M->bGateOpen && FVector::Dist2D(M->Hero->GetActorLocation(),M->ExitPoint)<165) Next=M->DepthIndex==5?TEXT("E — выйти из Бездны"):TEXT("E — спуститься глубже");
        Label(Next,42,114,.77f,Gold);
        Rect(593,374,14,2,White); Rect(599,368,2,14,White);
        auto Ability=[&](float Left,const FString& Name,float RemainingTime,FLinearColor Color){
            Rect(195+Left,607,188,57,Ink); Rect(195+Left,607,188,3,Color);
            Label(Name,204+Left,616,.66f,Color);
            Label(RemainingTime>0?FString::Printf(TEXT("%.1f с"),RemainingTime):FString(TEXT("Готово")),204+Left,640,.57f,White);
        };
        Ability(0,TEXT("ЛКМ   Клинок"),M->Shot,Gold);
        Ability(198,TEXT("Q   Бумеранг"),M->Fan/M->SkillRate(),Ice);
        Ability(396,TEXT("Пробел   Конус"),M->Pulse/M->SkillRate(),FLinearColor(.84,.5,1));
        Ability(594,TEXT("R   Семя порчи"),M->SeedCD/M->SkillRate(),FLinearColor(1,.44,.53));
        if(M->Fuse>0){
            auto V=Project(M->MarkPos+FVector(0,0,144));
            if(V.Z>0) DrawText(FString::Printf(TEXT("◆ %.1f"),M->Fuse),Gold,V.X,V.Y,GEngine->GetLargeFont(),S*.7);
        }
        if(M->FlashTime>0) for(int i=0;i<40;i++){
            double R=600*(1-M->FlashTime/.42);
            auto A=Project(M->MarkPos+Ray(i*PI/20)*R),B=Project(M->MarkPos+Ray((i+1)*PI/20)*R);
            if(A.Z>0&&B.Z>0)DrawLine(A.X,A.Y,B.X,B.Y,FLinearColor(1,.15,.4),3*S);
        }
        if(M->bHints) Label(TEXT("WASD   Ходьба    Shift   Бег    V   Камера   E   Арка   P   Пауза"),30,697,.72f,White);
        FVector Here=M->Hero->GetActorLocation();
        if(!M->bGateOpen) Label(FString::Printf(TEXT("Волны    %d / %d"),M->Cleared,M->Goal),970,675,.74f,Gold);
        else Label(FString::Printf(TEXT("Арка    %d м"),FMath::RoundToInt(FVector::Dist2D(Here,M->ExitPoint)/100.)),1010,675,.74f,Gold);
        if(M->Shot>M->SwingInterval()-.27f){
            for(int i=0;i<24;i++){
                double A=FMath::DegreesToRadians(M->ViewYaw)-1.17+.94*(M->SwingInterval()-M->Shot)/.27+i*.058;
                FVector L=Project(Here+Ray(A)*270),R=Project(Here+Ray(A+.058)*270);
                if(L.Z>0 && R.Z>0) DrawLine(L.X,L.Y,R.X,R.Y,Gold,S*(1+i*.24f));
            }
        }
        if(M->Pulse>4.65f){
            for(int i=0;i<48;i++){
                FVector V=M->Life->GetOwner()->GetActorLocation();
                double R=800*(5-M->Pulse)/.35; double Start=FMath::DegreesToRadians(M->ConeYaw)-PI/4;
                FVector A=Project(V+Ray(Start+i*PI/96)*R),B=Project(V+Ray(Start+(i+1)*PI/96)*R);
                if(A.Z>0 && B.Z>0) DrawLine(A.X,A.Y,B.X,B.Y,FLinearColor(.84,.5,1),3*S);
            }
        }
        return;
    }
    DrawRect(FLinearColor(0,.01,.03,.37),0,0,Canvas->SizeX,Canvas->SizeY);
    Rect(37,63,491,628,Gold); Rect(40,66,485,622,Ink); Rect(51,77,463,600,Gold); Rect(53,79,459,596,Ink);
    Label(TEXT("A B Y S S"),85,113,2.4f,White);
    auto State=M->Screen;
    bool Paused=State==ERiftScreen::Pause;
    Label(M->bSettings?TEXT("НАСТРОЙКИ"):Paused?TEXT("ПАУЗА"):State==ERiftScreen::Lost?TEXT("ВЫ ПАЛИ"):State==ERiftScreen::Won?TEXT("БЕЗДНА ЗАПЕЧАТАНА"):TEXT("ПОЛЕВОЙ ДНЕВНИК  /  05 СЛОЁВ"),87,206,.92f,Gold);
    float MX=-1,MY=-1;
    PlayerOwner->GetMousePosition(MX,MY);
    bool Click=PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    auto Button=[&](float B,FString T){
        bool Over=MX>X+85*S && MX<X+480*S && MY>Y+B*S && MY<Y+(B+62)*S;
        Rect(85,B,395,62,Over?Ice:Stone);
        Label(T,103,B+13,.95f,Over?Ink:White);
        return Over && Click;
    };
    const TCHAR* Levels[]={TEXT("Лёгкая"),TEXT("Обычная"),TEXT("Кошмар")};
    const TCHAR* Presets[]={TEXT("Низкая"),TEXT("Средняя"),TEXT("Высокая"),TEXT("Эпическая")};
    if(M->bSettings){
        if(Button(290,FString(TEXT("Графика    /    "))+Presets[M->Quality])){
            M->Quality=(M->Quality+1)%4;
            auto* Settings=GEngine->GetGameUserSettings();
            Settings->SetOverallScalabilityLevel(M->Quality);
            Settings->ApplySettings(false);
        }
        if(Button(370,M->bHints?TEXT("Подсказки    /    Вкл"):TEXT("Подсказки    /    Выкл"))){
            M->bHints=!M->bHints; M->SaveOptions();
        }
        if(Button(536,TEXT("Назад"))) M->bSettings=false;
    }else{
        if(Button(290,Paused?TEXT("Продолжить"):TEXT("Начать бой"))){
            if(Paused) M->SwitchScreen(ERiftScreen::Fight); else M->StartRun();
        }
        if(Paused){
            if(Button(370,TEXT("В главное меню"))) M->SwitchScreen(ERiftScreen::Title);
        }else if(Button(370,FString(TEXT("Сложность    /    "))+Levels[M->Difficulty])){
            M->Difficulty=(M->Difficulty+1)%3; M->SaveOptions();
        }
        if(Button(450,TEXT("Настройки"))) M->bSettings=true;
        if(Button(530,TEXT("Выход"))) PlayerOwner->ConsoleCommand(TEXT("quit"));
    }
}




