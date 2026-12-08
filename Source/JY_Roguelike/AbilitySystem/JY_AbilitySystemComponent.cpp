#include "AbilitySystem/JY_AbilitySystemComponent.h"
#include "System/JY_GameplayTags.h"
#include "AbilitySystem/Abilities/JY_GameplayAbility.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(JY_AbilitySystemComponent)

UJY_AbilitySystemComponent::UJY_AbilitySystemComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

// [OwnClient]
/* 엔진 기본은 눌림을 로컬로만 전하는데 WaitInputPress/Release 태스크는 복제 이벤트를 기다려 여기서 낸다 (Lyra와 같음) */
void UJY_AbilitySystemComponent::AbilitySpecInputPressed(FGameplayAbilitySpec& Spec) //override
{
	Super::AbilitySpecInputPressed(Spec);

	InvokeInputEventIfActive(Spec, EAbilityGenericReplicatedEvent::InputPressed);
}

// [OwnClient]
void UJY_AbilitySystemComponent::AbilitySpecInputReleased(FGameplayAbilitySpec& Spec) //override
{
	Super::AbilitySpecInputReleased(Spec);

	InvokeInputEventIfActive(Spec, EAbilityGenericReplicatedEvent::InputReleased);
}

// [OwnClient]
/* 대표 인스턴스는 InstancedPerActor에만 있다 — BP에서 인스턴싱 정책을 바꿀 수 있어 없으면 건너뛴다 */
void UJY_AbilitySystemComponent::InvokeInputEventIfActive(FGameplayAbilitySpec& Spec, EAbilityGenericReplicatedEvent::Type EventType)
{
	if (Spec.IsActive() == false)
		return;

	const UGameplayAbility* PrimaryInstance = Spec.GetPrimaryInstance();
	if (PrimaryInstance == nullptr)
		return;

	const FGameplayAbilityActivationInfo ActivationInfo = PrimaryInstance->GetCurrentActivationInfo();
	const FPredictionKey OriginalPredictionKey = ActivationInfo.GetActivationPredictionKey();
	InvokeReplicatedEvent(EventType, Spec.Handle, OriginalPredictionKey);
}

// [OwnClient]
/* 조준 중(땅 조준 등 확정 대기)이면 공격 입력은 발동 대신 확정 — 엔진 입력 번호 방식의 확정 입력과 같은 규칙 (AbilitySystemComponent_Abilities.cpp:2796) */
void UJY_AbilitySystemComponent::AbilityInputTagPressed(const FGameplayTag& InputTag)
{
	if (InputTag == JYGameplayTags::InputTag_Attack && GenericLocalConfirmCallbacks.IsBound() == true)
	{
		LocalInputConfirm();
		return;
	}

	for (const FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities.Items)
	{
		if (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputTag) == true)
		{
			InputPressedSpecHandles.AddUnique(AbilitySpec.Handle);
			InputHeldSpecHandles.AddUnique(AbilitySpec.Handle);
		}
	}
}

// [OwnClient]
void UJY_AbilitySystemComponent::AbilityInputTagReleased(const FGameplayTag& InputTag)
{
	for (const FGameplayAbilitySpec& AbilitySpec : ActivatableAbilities.Items)
	{
		if (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputTag) == true)
		{
			InputReleasedSpecHandles.AddUnique(AbilitySpec.Handle);
			InputHeldSpecHandles.Remove(AbilitySpec.Handle);
		}
	}
}

// [OwnClient] AJY_PlayerController::PostProcessInput에서 매 프레임
/* 한 프레임 입력을 다 모은 뒤 발동 — 같은 프레임의 이동 입력(대시 방향)을 어빌리티가 읽을 수 있다 */
void UJY_AbilitySystemComponent::ProcessAbilityInput(float DeltaTime, bool bGamePaused)
{
	TArray<FGameplayAbilitySpecHandle> AbilitiesToActivate;

	for (const FGameplayAbilitySpecHandle& SpecHandle : InputHeldSpecHandles)
	{
		const FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(SpecHandle);
		if (AbilitySpec == nullptr || AbilitySpec->IsActive() == true)
			continue;

		const UJY_GameplayAbility* AbilityCDO = Cast<UJY_GameplayAbility>(AbilitySpec->Ability);
		if (AbilityCDO != nullptr && AbilityCDO->GetActivationPolicy() == EJY_AbilityActivationPolicy::WhileInputActive)
		{
			AbilitiesToActivate.AddUnique(SpecHandle);
		}
	}

	for (const FGameplayAbilitySpecHandle& SpecHandle : InputPressedSpecHandles)
	{
		FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(SpecHandle);
		if (AbilitySpec == nullptr)
			continue;

		AbilitySpec->InputPressed = true;
		if (AbilitySpec->IsActive() == true)
		{
			AbilitySpecInputPressed(*AbilitySpec);
			continue;
		}

		const UJY_GameplayAbility* AbilityCDO = Cast<UJY_GameplayAbility>(AbilitySpec->Ability);
		if (AbilityCDO != nullptr && AbilityCDO->GetActivationPolicy() == EJY_AbilityActivationPolicy::OnInputTriggered)
		{
			AbilitiesToActivate.AddUnique(SpecHandle);
		}
	}

	for (const FGameplayAbilitySpecHandle& SpecHandle : AbilitiesToActivate)
	{
		TryActivateAbility(SpecHandle);
	}

	for (const FGameplayAbilitySpecHandle& SpecHandle : InputReleasedSpecHandles)
	{
		FGameplayAbilitySpec* AbilitySpec = FindAbilitySpecFromHandle(SpecHandle);
		if (AbilitySpec == nullptr)
			continue;

		AbilitySpec->InputPressed = false;
		if (AbilitySpec->IsActive() == true)
		{
			AbilitySpecInputReleased(*AbilitySpec);
		}
	}

	InputPressedSpecHandles.Reset();
	InputReleasedSpecHandles.Reset();
}

// [OwnClient]
/* 어빌리티 스펙은 소유 클라에만 복제된다 — 서버는 이 함수가 안 불린다 */
void UJY_AbilitySystemComponent::OnRep_ActivateAbilities() //override
{
	Super::OnRep_ActivateAbilities();

	OnAbilitiesReplicated.Broadcast();
}

// [Server] [OwnClient]
/* 서버는 ModifyActiveEffectStartTime에서, 조종 클라는 바뀐 시작 시각이 복제돼 올 때 불린다 (GameplayEffect.cpp:2915) */
void UJY_AbilitySystemComponent::OnGameplayEffectDurationChange(FActiveGameplayEffect& ActiveEffect) //override
{
	Super::OnGameplayEffectDurationChange(ActiveEffect);

	OnGEDurationChanged.Broadcast();
}

// [Server]
/* 시작 시각을 당기면 엔진이 타이머를 다시 맞추고 지난 GE는 지우며 소유 클라에 복제한다 (GameplayEffect.cpp:5674) */
void UJY_AbilitySystemComponent::ReduceCooldowns(float Rate)
{
	if (IsOwnerActorAuthoritative() == false)
		return;

	const FGameplayTagContainer CooldownTags(JYGameplayTags::Cooldown);
	const FGameplayEffectQuery CooldownQuery = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(CooldownTags);
	const TArray<FActiveGameplayEffectHandle> CooldownHandles = GetActiveEffects(CooldownQuery);

	/*
	 * 다 줄어든 GE는 CheckDuration이 지우는데, 잠금이 없으면 바로 배열에서 빠져 엔진이 그 뒤에 쓰는 포인터가 엉뚱한 GE를 가리킨다.
	 * 잠가 두면 지우기가 잠금이 풀릴 때로 미뤄진다 (GameplayEffect.cpp:4886)
	 */
	FScopedActiveGameplayEffectLock ActiveScopeLock(ActiveGameplayEffects);
	for (const FActiveGameplayEffectHandle& CooldownHandle : CooldownHandles)
	{
		const float Duration = GetGameplayEffectDuration(CooldownHandle);
		ModifyActiveEffectStartTime(CooldownHandle, -Duration * Rate);
	}
}
