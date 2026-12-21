#include "SkillHUDWidget.h"
#include "SkillManager.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "HealthComponent.h"
#include "GameFramework/Character.h"

void USkillHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ConeKeyText) ConeKeyText->SetText(ConeDisplayKey);
	if (BoomerangKeyText) BoomerangKeyText->SetText(BoomerangDisplayKey);
	if (SeedKeyText) SeedKeyText->SetText(SeedDisplayKey);

	if (ConeCooldownBar) ConeCooldownBar->SetPercent(0.0f);
	if (BoomerangCooldownBar) BoomerangCooldownBar->SetPercent(0.0f);
	if (SeedCooldownBar) SeedCooldownBar->SetPercent(0.0f);

	if (ACharacter* PlayerChar = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0))
	{
		LinkedSkillManager = PlayerChar->FindComponentByClass<USkillManager>();
		if (LinkedSkillManager)
		{
			LinkedSkillManager->OnConeSkillActivated.AddDynamic(this, &USkillHUDWidget::HandleConeActivated);
			LinkedSkillManager->OnBoomerangActivated.AddDynamic(this, &USkillHUDWidget::HandleBoomerangActivated);
			LinkedSkillManager->OnSeedSkillActivated.AddDynamic(this, &USkillHUDWidget::HandleSeedActivated);
		}
		if (UHealthComponent* HealthComp = PlayerChar->FindComponentByClass<UHealthComponent>())
		{
			HealthComp->OnHealthChanged.AddDynamic(this, &USkillHUDWidget::HandlePlayerHealthChanged);
			if (PlayerHealthBar)
			{
				PlayerHealthBar->SetPercent(HealthComp->GetHealthPercent());
			}
		}

	}
}

void USkillHUDWidget::HandleConeActivated(float CooldownDuration)
{
	ConeTotalCooldown = FMath::Max(CooldownDuration, 0.01f);
	if (ConeCooldownBar) ConeCooldownBar->SetPercent(1.0f);
}

void USkillHUDWidget::HandleBoomerangActivated(float CooldownDuration)
{
	BoomerangTotalCooldown = FMath::Max(CooldownDuration, 0.01f);
	if (BoomerangCooldownBar) BoomerangCooldownBar->SetPercent(1.0f);
}

void USkillHUDWidget::HandleSeedActivated(float CooldownDuration)
{
	SeedTotalCooldown = FMath::Max(CooldownDuration, 0.01f);
	if (SeedCooldownBar) SeedCooldownBar->SetPercent(1.0f);
}

void USkillHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!LinkedSkillManager) return;

	float GlobalRemaining = LinkedSkillManager->GetGlobalRemainingCooldown();
	float GlobalTotal = FMath::Max(LinkedSkillManager->GetGlobalCooldownDuration(), 0.01f);
	float GlobalPercent = LinkedSkillManager->IsGlobalCooldownActive() ? (GlobalRemaining / GlobalTotal) : 0.0f;

	//Шкала Конуса
	if (ConeCooldownBar)
	{
		float ConePercent = 0.0f;
		if (!LinkedSkillManager->CanUseConeSkill())
		{
			ConePercent = LinkedSkillManager->GetConeRemainingCooldown() / ConeTotalCooldown;
		}
		ConeCooldownBar->SetPercent(FMath::Max(ConePercent, GlobalPercent));
	}

	//Шкала Бумеранга
	if (BoomerangCooldownBar)
	{
		float BoomerangPercent = 0.0f;
		if (!LinkedSkillManager->CanUseBoomerang())
		{
			BoomerangPercent = LinkedSkillManager->GetBoomerangRemainingCooldown() / BoomerangTotalCooldown;
		}
		BoomerangCooldownBar->SetPercent(FMath::Max(BoomerangPercent, GlobalPercent));
	}

	//Шкала Семени порчи
	if (SeedCooldownBar)
	{
		float SeedPercent = 0.0f;
		if (!LinkedSkillManager->CanUseSeedSkill())
		{
			SeedPercent = LinkedSkillManager->GetSeedRemainingCooldown() / SeedTotalCooldown;
		}
		SeedCooldownBar->SetPercent(FMath::Max(SeedPercent, GlobalPercent));
	}
}
void USkillHUDWidget::HandlePlayerHealthChanged(float CurrentHealth, float MaxHealth)
{
	if (PlayerHealthBar && MaxHealth > 0.0f)
	{
		PlayerHealthBar->SetPercent(CurrentHealth / MaxHealth);
	}
}
