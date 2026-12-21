#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "RiftMode.generated.h"

enum class ERiftScreen : uint8 { Title, Fight, Pause, Pack, Lost, Won };

UCLASS()
class ABYSS_API ARiftMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARiftMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void SwitchScreen(ERiftScreen Next);
    void StartRun();
    void SaveOptions();
    ERiftScreen Screen = ERiftScreen::Title;
    int32 Difficulty=1, Quality=2, Wave=0;
    bool bSettings=false, bHints=true;
    float Pulse=0, Fan=0, UntilWave=0;
    TWeakObjectPtr<AActor> Island, Scenery;
    int32 Power=0, Dexterity=0, Intellect=0, Armor=0;
    float BladeDamage() const { return 65*(1+Power*.01f); }
    float ThrowDamage() const { return 47*(1+Dexterity*.01f); }
    float SpellDamage(float Base) const { return Base*(1+Intellect*.01f); }
    float SwingInterval() const { return .42f/(1+Dexterity*.004f); }
    int32 Haste=0, Magnet=0, Boots=0, Reach=0, PackPage=1;
    float PickupPose=0;
    float SkillRate()const{return 1+Haste*.004f;}
    FVector Constrain(FVector Q,double Padding=0)const;
    UPROPERTY() TArray<TObjectPtr<class UProceduralMeshComponent>> Rig;
    float Pace() const { return 1+(Dexterity+Boots)*.002f; }
    ERiftScreen ReturnTo=ERiftScreen::Fight;
    UPROPERTY() TObjectPtr<class UInventoryComponent> Pack;
    UPROPERTY() TArray<TObjectPtr<class UItemDefinition>> Definitions;
    TWeakObjectPtr<class AEnemyCharacter> Mark;
    FVector MarkPos=FVector::ZeroVector;
    float SeedCD=0, Fuse=0, Accumulated=0, ConeYaw=0, FlashTime=0;
    UFUNCTION()
    void RegisterHit(AActor* Damaged, float Amount, const class UDamageType* Kind, AController* InstigatorController, AActor* Source);
    bool bFirst=false;
    int32 Goal=2, Cleared=0;
    bool bGateOpen=false;
    float Stride=0, Phase=0;
    TArray<int32> Ranks;
    TMap<int32,int32> Alive;
    int32 DepthIndex=0, ThemeIndex=1;
    FVector ExitPoint=FVector::ZeroVector;
    TArray<int32> Remaining;
    float ViewYaw=0, ViewPitch=-9;
    TArray<TWeakObjectPtr<AActor>> Relics;
    friend class ARiftHUD;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> GroundPaint;
    UPROPERTY() TObjectPtr<class UHealthComponent> Life;
private:
    void BuildArena();
    void SpawnWave();
    void Decorate(AActor* Unit, bool bHero, bool bBoss);
    UPROPERTY() TObjectPtr<class AAbyssCharacter> Hero;
    UPROPERTY() TObjectPtr<class ACameraActor> Eye;
    UPROPERTY() TObjectPtr<class UStaticMesh> BoxMesh;
    UPROPERTY() TObjectPtr<class UStaticMesh> DiscMesh;
    UPROPERTY() TObjectPtr<class UMaterialInterface> Paint;
    TArray<TWeakObjectPtr<class AEnemyCharacter>> Mob;
    TArray<TWeakObjectPtr<class AABoomerangP>> Blades;
    float Shot=0, Hurt=0, Delay=0;
};

UCLASS()
class ABYSS_API ARiftHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
