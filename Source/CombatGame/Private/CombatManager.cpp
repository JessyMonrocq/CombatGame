#include "CombatManager.h"

ACombatManager::ACombatManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ACombatManager::BeginPlay()
{
	Super::BeginPlay();

	SetCombatPhase(ECombatPhase::Initialization);
	CombatResult = ECombatResult::None;
	CharactersTurnQueue.Empty();

	GetWorldTimerManager().SetTimer(
		CombatTimerHandle,
		this,
		&ACombatManager::InitializeCombat,
		StartingDelay,
		false
	);
}

void ACombatManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearCombatTimer();

	Super::EndPlay(EndPlayReason);
}

void ACombatManager::InitializeCombat()
{
	if (!IsValid(PlayerCharacter) || !IsValid(EnemyCharacter))
	{
		UE_LOG(LogTemp, Warning, TEXT("Player OR Enemy character missing from Combat Manager!"));
		return;
	}
	if (!PlayerCharacter->CharacterStats || !EnemyCharacter->CharacterStats)
	{
		UE_LOG(LogTemp, Warning, TEXT("Player OR Enemy character has no CharacterStats!"));
		return;
	}

	PlayerCharacter->InitializeCharacter();
	EnemyCharacter->InitializeCharacter();

	if (PlayerCharacter->IsDead() || EnemyCharacter->IsDead())
	{
		UE_LOG(LogTemp, Warning, TEXT("Player OR Enemy character dead before combat start!"));
		return;
	}

	SetCombatPhase(ECombatPhase::AwaitingPlayerAction);
	OnPlayerTurn.Broadcast(true);
}

void ACombatManager::PlayerAttack()
{
	if (CombatPhase != ECombatPhase::AwaitingPlayerAction) 
	{
		return;
	}

	PlayerCombatAction = ECombatAction::Attack;

	OnPlayerTurn.Broadcast(false);
	SetCombatPhase(ECombatPhase::AwaitingEnemyAction);

	GetWorldTimerManager().SetTimer(
		CombatTimerHandle,
		this,
		&ACombatManager::EnemyAttack,
		ActionDelay,
		false
	);
}

void ACombatManager::EnemyAttack()
{
	if (CombatPhase != ECombatPhase::AwaitingEnemyAction)
	{
		return;
	}

	EnemyCombatAction = ECombatAction::Attack;

	SetCombatPhase(ECombatPhase::ExecutingActions);
	
	GetWorldTimerManager().SetTimer(
		CombatTimerHandle,
		this,
		&ACombatManager::SetCharactersTurnQueue,
		ActionDelay,
		false
	);
}

void ACombatManager::ExecuteAttack(ACombatCharacter* Attacker, ACombatCharacter* Target) 
{
	if (!IsValid(Attacker) || !IsValid(Target))
	{
		UE_LOG(LogTemp, Warning, TEXT("Character OR Target not valid references!"));
		return;
	}

	const float Damage = Attacker->GetCurrentDamage();

	const FText AttackLogText = FText::Format(
		NSLOCTEXT("Combat", "AttackLog", "{0} attacks {1} for {2} damage!"),
		FText::FromString(Attacker->GetActorNameOrLabel()),
		FText::FromString(Target->GetActorNameOrLabel()),
		FText::AsNumber(Damage)
	);
	OnCombatInfos.Broadcast(AttackLogText);

	Target->ReceiveDamage(Damage);

	if (CheckCombatEnd())
	{
		return;
	}

	GetWorldTimerManager().SetTimer(
		CombatTimerHandle,
		this,
		&ACombatManager::ExecuteCombatTurn,
		ActionDelay,
		false
	);
}

void ACombatManager::SetCharactersTurnQueue()
{
	CharactersTurnQueue.Empty();
	const bool turn = PlayerCharacter->GetCurrentSpeed() >= EnemyCharacter->GetCurrentSpeed();
	if (turn)
	{
		CharactersTurnQueue.Enqueue(PlayerCharacter);
		CharactersTurnQueue.Enqueue(EnemyCharacter);
	}
	else 
	{
		CharactersTurnQueue.Enqueue(EnemyCharacter);
		CharactersTurnQueue.Enqueue(PlayerCharacter);
	}

	SetCombatPhase(ECombatPhase::ExecutingActions);
	ExecuteCombatTurn();
}

void ACombatManager::ExecuteCombatTurn()
{
	if (CombatPhase != ECombatPhase::ExecutingActions)
	{
		return;
	}

	TObjectPtr<ACombatCharacter> CurrentCharacter;

	if (!CharactersTurnQueue.Peek(CurrentCharacter))
	{
		// END Turn;
		CharactersTurnQueue.Empty();

		PlayerCombatAction = ECombatAction::None;
		EnemyCombatAction = ECombatAction::None;

		SetCombatPhase(ECombatPhase::AwaitingPlayerAction);
		OnPlayerTurn.Broadcast(true);
		return;
	}

	if (CurrentCharacter == PlayerCharacter && PlayerCombatAction == ECombatAction::Attack)
	{
		ExecuteAttack(PlayerCharacter, EnemyCharacter);
	}
	else if (CurrentCharacter == EnemyCharacter && EnemyCombatAction == ECombatAction::Attack)
	{
		ExecuteAttack(EnemyCharacter, PlayerCharacter);
	}

	if (CombatPhase == ECombatPhase::Finished)
	{
		return;
	}

	CharactersTurnQueue.Pop();
}

void ACombatManager::SetCombatPhase(ECombatPhase NewPhase) 
{
	if (CombatPhase == NewPhase)
	{
		return;
	}

	CombatPhase = NewPhase;

	const FText& CombatPhaseText = UEnum::GetDisplayValueAsText(CombatPhase);
	OnCombatPhaseChanged.Broadcast(CombatPhaseText);
}

bool ACombatManager::CheckCombatEnd()
{
	if (EnemyCharacter->IsDead())
	{
		CombatResult = ECombatResult::Victory;
	}
	else if (PlayerCharacter->IsDead())
	{
		CombatResult = ECombatResult::Defeat;
	}
	else 
	{
		return false;
	}

	ClearCombatTimer();
	CharactersTurnQueue.Empty();
	SetCombatPhase(ECombatPhase::Finished);

	const FText& CombatResultText = UEnum::GetDisplayValueAsText(CombatResult);
	OnCombatEnded.Broadcast(CombatResultText);

	return true;
}

void ACombatManager::ClearCombatTimer()
{
	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(CombatTimerHandle);
	}
}
