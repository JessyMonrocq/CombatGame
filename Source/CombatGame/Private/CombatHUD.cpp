#include "CombatHUD.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Kismet/GameplayStatics.h"
#include "TypeTween.h"

// Delay macro from @AGuappo
#define DELAY(time, block)\
{\
FTimerHandle TimerHandle;\
GetWorld()->GetTimerManager().SetTimer(TimerHandle, [&]()block, time, false);\
}

void UCombatHUD::NativeConstruct()
{
	Super::NativeConstruct();

	AttackButton->SetVisibility(ESlateVisibility::Hidden);
	CombatInfosTextBlock->SetVisibility(ESlateVisibility::Hidden);
	CombatResultTextBlock->SetVisibility(ESlateVisibility::Hidden);
	PlayerHealthBar->SetVisibility(ESlateVisibility::Hidden);
	EnemyHealthBar->SetVisibility(ESlateVisibility::Hidden);

	if (!IsDesignTime())
	{
		CombatManagerRef = Cast<ACombatManager>(UGameplayStatics::GetActorOfClass(this, ACombatManager::StaticClass()));
	}

	if (IsValid(CombatManagerRef))
	{
		CombatManagerRef->OnPlayerTurn.AddDynamic(this, &UCombatHUD::DisplayAttackButton);
		CombatManagerRef->OnCombatPhaseChanged.AddDynamic(this, &UCombatHUD::DisplayCombatState);
		CombatManagerRef->OnCombatEnded.AddDynamic(this, &UCombatHUD::DisplayCombatResult);
		CombatManagerRef->OnCombatInfos.AddDynamic(this, &UCombatHUD::DisplayCombatInfos);

		if (IsValid(CombatManagerRef->PlayerCharacter))
		{
			CombatManagerRef->PlayerCharacter->OnHealthChanged.AddDynamic(this, &UCombatHUD::UpdatePlayerHealth);
		}

		if (IsValid(CombatManagerRef->EnemyCharacter))
		{
			CombatManagerRef->EnemyCharacter->OnHealthChanged.AddDynamic(this, &UCombatHUD::UpdateEnemyHealth);
		}
	}
}

void UCombatHUD::NativeDestruct()
{
	if (IsValid(CombatManagerRef))
	{
		CombatManagerRef->OnPlayerTurn.RemoveDynamic(this, &UCombatHUD::DisplayAttackButton);
		CombatManagerRef->OnCombatPhaseChanged.RemoveDynamic(this, &UCombatHUD::DisplayCombatState);
		CombatManagerRef->OnCombatEnded.RemoveDynamic(this, &UCombatHUD::DisplayCombatResult);
		CombatManagerRef->OnCombatInfos.RemoveDynamic(this, &UCombatHUD::DisplayCombatInfos);

		if (IsValid(CombatManagerRef->PlayerCharacter))
		{
			CombatManagerRef->PlayerCharacter->OnHealthChanged.RemoveDynamic(this, &UCombatHUD::UpdatePlayerHealth);
		}

		if (IsValid(CombatManagerRef->EnemyCharacter))
		{
			CombatManagerRef->EnemyCharacter->OnHealthChanged.RemoveDynamic(this, &UCombatHUD::UpdateEnemyHealth);
		}
	}

	Super::NativeDestruct();
}

// --- Public Methods ---

void UCombatHUD::DisplayAttackButton(bool Display)
{
	AttackButton->SetIsEnabled(Display);
	AttackButton->SetVisibility(Display ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
}

void UCombatHUD::DisplayCombatState(const FText CombatState)
{
	CombatStateTextBlock->SetText(CombatState);
}


void UCombatHUD::DisplayCombatResult(const FText CombatResult)
{
	if (CombatResultTextBlock->GetVisibility() == ESlateVisibility::Hidden)
	{
		CombatResultTextBlock->SetVisibility(ESlateVisibility::Visible);
	}

	CombatResultTextBlock->SetText(CombatResult);
}

void UCombatHUD::DisplayCombatInfos(const FText CombatInfosText)
{
	if (CombatInfosTextBlock->GetVisibility() == ESlateVisibility::Hidden)
	{
		CombatInfosTextBlock->SetVisibility(ESlateVisibility::Visible);
	}

	CombatInfosTextBlock->SetText(CombatInfosText);

	DELAY(CombatInfosTime, { CombatInfosTextBlock->SetVisibility(ESlateVisibility::Hidden); });
}

// --- Private Methods ---

void UCombatHUD::UpdatePlayerHealth(float CurrentHealth, float MaxHealth)
{
	if (PlayerHealthBar->GetVisibility() == ESlateVisibility::Hidden)
	{
		PlayerHealthBar->SetVisibility(ESlateVisibility::Visible);
	}

	const float CurrentPercent = PlayerHealthBar->GetPercent();
	const float TargetPercent = CurrentHealth / MaxHealth;

	TypeTween::Tween<float>(this).From(CurrentPercent).To(TargetPercent).Duration(HealthTweenDuration).Ease(HealthTweenEaseType).OnUpdate([this](float Percent)
		{
			PlayerHealthBar->SetPercent(Percent);
		});
}

void UCombatHUD::UpdateEnemyHealth(float CurrentHealth, float MaxHealth)
{
	if (EnemyHealthBar->GetVisibility() == ESlateVisibility::Hidden)
	{
		EnemyHealthBar->SetVisibility(ESlateVisibility::Visible);
	}

	const float CurrentPercent = EnemyHealthBar->GetPercent();
	const float TargetPercent = CurrentHealth / MaxHealth;

	TypeTween::Tween<float>(this).From(CurrentPercent).To(TargetPercent).Duration(HealthTweenDuration).Ease(HealthTweenEaseType).OnUpdate([this](float Percent)
		{
			EnemyHealthBar->SetPercent(Percent);
		});
}