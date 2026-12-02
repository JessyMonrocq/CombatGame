#include "CombatManager.h"

ACombatManager::ACombatManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ACombatManager::BeginPlay()
{
	Super::BeginPlay();

	SetCombatState(ECombatState::NotStarted);
	SetCombatPhase(ECombatPhase::WaitingForAction);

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

	SetCombatState(ECombatState::InProgress);

	CurrentTurn = 
		PlayerCharacter->GetCurrentSpeed() >= EnemyCharacter->GetCurrentSpeed() 
		? ECombatTurn::PlayerTurn 
		: ECombatTurn::EnemyTurn;

	SetCombatPhase(ECombatPhase::WaitingForAction);

	OnPlayerTurn.Broadcast(CurrentTurn == ECombatTurn::PlayerTurn);

	if (CurrentTurn == ECombatTurn::EnemyTurn)
	{
		// TODO : Handle Enemy's turn in different script
		GetWorldTimerManager().SetTimer(
			CombatTimerHandle,
			this,
			&ACombatManager::ExecuteEnemyAttack,
			ActionDelay,
			false
		);
	}
}

void ACombatManager::PlayerAttack()
{
	if (CombatState != ECombatState::InProgress || CombatPhase != ECombatPhase::WaitingForAction || CurrentTurn != ECombatTurn::PlayerTurn) 
	{
		return;
	}

	ExecutePlayerAttack();
}

void ACombatManager::ExecutePlayerAttack()
{
	ExecuteAttack(PlayerCharacter, EnemyCharacter);
}

void ACombatManager::ExecuteEnemyAttack()
{
	if (CombatState != ECombatState::InProgress || CombatPhase != ECombatPhase::WaitingForAction || CurrentTurn != ECombatTurn::EnemyTurn)
	{
		return;
	}

	ExecuteAttack(EnemyCharacter, PlayerCharacter);
}

void ACombatManager::ExecuteAttack(ACombatCharacter* Attacker, ACombatCharacter* Target) 
{
	if (!IsValid(Attacker) || !IsValid(Target))
	{
		UE_LOG(LogTemp, Warning, TEXT("Character OR Target not valid references!"));
		return;
	}

	SetCombatPhase(ECombatPhase::ExecutingAction);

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
		&ACombatManager::EndTurn,
		ActionDelay,
		false
	);
}

void ACombatManager::EndTurn()
{
	CurrentTurn = 
		CurrentTurn == ECombatTurn::PlayerTurn 
		? ECombatTurn::EnemyTurn 
		: ECombatTurn::PlayerTurn;

	SetCombatPhase(ECombatPhase::WaitingForAction);

	OnPlayerTurn.Broadcast(CurrentTurn == ECombatTurn::PlayerTurn);

	// TODO : Replace with an enemy AI manager that handles the attack once given turn
	if (CurrentTurn == ECombatTurn::EnemyTurn)
	{
		GetWorldTimerManager().SetTimer(
			CombatTimerHandle,
			this,
			&ACombatManager::ExecuteEnemyAttack,
			ActionDelay,
			false
		);
	}
}

void ACombatManager::SetCombatState(ECombatState NewState) 
{
	if (CombatState == NewState) 
	{
		return;
	}

	CombatState = NewState;

	const FText& msg = UEnum::GetDisplayValueAsText(CombatState);
	OnCombatStateChanged.Broadcast(msg);
}

void ACombatManager::SetCombatPhase(ECombatPhase NewPhase) 
{
	CombatPhase = NewPhase;
}

bool ACombatManager::CheckCombatEnd()
{
	if (EnemyCharacter->IsDead())
	{
		EndCombat(ECombatState::Victory);
		return true;
	}

	if (PlayerCharacter->IsDead())
	{
		EndCombat(ECombatState::Defeat);
		return true;
	}

	return false;
}

void ACombatManager::EndCombat(ECombatState FinalState)
{
	if (CombatState != ECombatState::InProgress)
	{
		return;
	}

	ClearCombatTimer();
	SetCombatState(FinalState);
	SetCombatPhase(ECombatPhase::WaitingForAction);
}

void ACombatManager::ClearCombatTimer()
{
	if (GetWorld())
	{
		GetWorldTimerManager().ClearTimer(CombatTimerHandle);
	}
}
