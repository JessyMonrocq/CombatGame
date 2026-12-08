#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CombatCharacter.h"
#include "CombatManager.generated.h"

UENUM(BlueprintType)
enum class ECombatPhase : uint8
{
	Initialization,
	AwaitingPlayerAction,
	AwaitingEnemyAction,
	ExecutingActions,
	Finished
};

UENUM(BlueprintType)
enum class ECombatResult : uint8
{
	None,
	Victory,
	Defeat
};

UENUM(BlueprintType)
enum class ECombatAction : uint8
{
	None,
	Attack
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnCombatPhaseChanged,
	FText,
	CombatPhase
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnCombatEnded,
	FText,
	CombatResult
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnPlayerTurn,
	bool,
	PlayerTurn
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnCombatInfos,
	FText,
	CombatInfosText
);

UCLASS()
class COMBATGAME_API ACombatManager : public AActor
{
	GENERATED_BODY()
	
// --- Properties ---
public:

	UPROPERTY(BlueprintAssignable, Category = "Combat Events")
	FOnCombatPhaseChanged OnCombatPhaseChanged;
	UPROPERTY(BlueprintAssignable, Category = "Combat Events")
	FOnCombatEnded OnCombatEnded;
	UPROPERTY(BlueprintAssignable, Category = "Combat Events")
	FOnPlayerTurn OnPlayerTurn;
	UPROPERTY(BlueprintAssignable, Category = "Combat Events")
	FOnCombatInfos OnCombatInfos;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<ACombatCharacter> PlayerCharacter;
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<ACombatCharacter> EnemyCharacter;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	ECombatPhase CombatPhase = ECombatPhase::Initialization;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	ECombatResult CombatResult = ECombatResult::None;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	ECombatAction PlayerCombatAction = ECombatAction::None;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	ECombatAction EnemyCombatAction = ECombatAction::None;
private:

	TQueue<TObjectPtr<ACombatCharacter>> CharactersTurnQueue;

	const float StartingDelay = 2.5f;
	const float ActionDelay = 2.0f;

	FTimerHandle CombatTimerHandle;

// --- Methods ---
public:	
	ACombatManager();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void PlayerAttack();	

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	void InitializeCombat();

	void EnemyAttack();
	void ExecuteAttack(ACombatCharacter* Attacker, ACombatCharacter* Target);

	void SetCharactersTurnQueue();
	void ExecuteCombatTurn();

	void SetCombatPhase(ECombatPhase NewPhase);
	bool CheckCombatEnd();
	void ClearCombatTimer();
};
