# DanzmannAbilities

A Gameplay Ability System (GAS) layer built around **Gameplay Bundles** -- Data Assets that package everything an Actor needs (Gameplay Abilities, Gameplay Effects, Attribute Sets, replicated loose Gameplay Tags, Attribute overrides) and grant them to an Ability System Component in one call. The plugin expands the engine ASC, wires Gameplay Ability inputs through `DanzmannInput`, and replaces the engine's Attribute-defaults mechanism with a Group/Level-aware Attribute Set Initter driven by Curve Tables.

Designed so a Pawn variant is configured entirely in data: a `UDanzmannPawnDefinition` (from [`DanzmannExperiences`](https://github.com/iVcente/DanzmannExperiences)) lists the Gameplay Bundles to grant, and the ASC owns the granted handles so teardown revokes cleanly.

Install the plugin and [DanzmannInput](https://github.com/iVcente/DanzmannInput) under the project's `Plugins` directory. The descriptor also enables Unreal's GameplayAbilities plugin.

> Set the project's `AbilitySystemGlobalsClassName` variable in `Config/DefaultGame.ini` so the custom Attribute Set Initter and helpers are used:
> ```ini
> [/Script/GameplayAbilities.AbilitySystemGlobals]
> AbilitySystemGlobalsClassName=/Script/DanzmannAbilities.DanzmannAbilitySystemGlobals
> ```
> Attribute base values are sourced from the Curve Tables listed under `Project Settings -> GameplayAbilities -> Global Attribute Set Defaults Table Names`. Without at least one table the Attribute Set Initter has nothing to initialize from.

## Concepts

### Ability System Component

- `UDanzmannAbilitySystemComponent` (`UAbilitySystemComponent`, implements `IDanzmannInputBinderInterface`): the expanded ASC. Granted via Gameplay Bundles, input-bound via `DanzmannInput`, and Group/Level aware for Attribute initialization.
  - `Initialize(Owner, Avatar)`: call on both server and client. Wraps `InitAbilityActorInfo()` and flips a replicated `bInitialized` flag on the server. Calling it again with the same Actors only refreshes the actor info, so call it on every possession change. `UDanzmannPawnInitializationComponent` (from `DanzmannExperiences`) does all of this for a Pawn that is both Owner and Avatar;
  - `OnInitialization(Delegate)` (C++) / `WaitAbilitySystemComponentInitialization()` (Blueprint async node): fires immediately if already initialized, otherwise on the `bInitialized` OnRep. It only says that the server has set its actor info. Attribute Sets and Gameplay Abilities can arrive later on a client;
  - `OnAttributeSetsChanged()`: broadcasts when Attribute Sets are added or removed, including by replication. Use it before reading an Attribute whose set may not have arrived;
  - `BindInputActions(EIC, Profile)`: the `IDanzmannInputBinderInterface` hook. Iterates the profile's `GameplayAbilityInputActions` and binds each Tag's pressed (`Triggered`) and released (`Completed`) events, routing them through `AbilitySpecInputPressed()`/`AbilitySpecInputReleased()` into GAS. Every listed Tag is bound regardless of whether the matching Gameplay Ability has been granted yet;
  - `GrantGameplayBundle()`/`RevokeGameplayBundle(PrimaryAssetId)` / `RevokeAllGrantedGameplayBundles()`: grant/revoke bundles. Only the server grants, and a bundle that is already granted is ignored with a warning. These grants are named by `FPrimaryAssetId` so the identifier vocabulary matches Experiences and Pawn Data. A grant sets the initial values of the Attribute Sets it adds and leaves every other Attribute as it is. A bundle that only changes Group or Level refreshes nothing, so call `SetLevel()` for that;
  - `GrantGameplayBundleFromSource(Bundle, Source)`/`RevokeGameplayBundleGrant(GrantId)`: one grant per call for things that come and go, such as weapons. Grants can overlap, even with the same bundle, and are revoked in any order by their ID. The source becomes the `SourceObject` of the granted abilities. A revoke cancels active abilities first. Such a grant never changes Group or Level, and only overrides Attributes of the Attribute Sets it adds, so equipping again doesn't refill Health;
  - `GetGrantedAbilitySpecHandles(GrantId)`: gets the Ability Specs associated with a source grant. `OnAbilitySpecsChanged()` broadcasts when an ability is given or replication updates may have changed the specs;
  - `SetLevel(NewLevel, bUpdateAttributes)` / `GetLevel()`, `GetGroup()`, `UpdateAttributesValues()`: Group and Level feed the Attribute Set Initter. Change Level on the server. With attribute updates enabled, the initter applies eligible Curve Table values, writing maximum attributes before the current values they cap.

### Gameplay Bundles

- `UDanzmannGameplayBundle` (`UPrimaryDataAsset`): one immutable package granted to an ASC. Fields:
  - `AttributeSets`: `TSubclassOf<UAttributeSet>` to add;
  - `GameplayEffects`: `FDanzmannGameplayBundle_GameplayEffect` entries (class + level), applied on grant;
  - `GameplayAbilities`: `FDanzmannGameplayBundle_GameplayAbility` entries (class, level, optional `InputGameplayTag` binding, `bActivateImmediately`);
  - `ReplicatedLooseGameplayTags`: a Tag container granted as replicated loose Tags;
  - Optional overrides (`bOverride*` toggles): `OverridenAttributesValues` (per-Attribute base values that win over the Curve Tables), `Group`, and `Level`;
  - `GetPrimaryAssetId()` uses a single static `PrimaryAssetType` (`"GameplayBundle"`), kept explicit so subclasses share one identifier namespace.
- `FDanzmannGameplayBundle_GrantedHandles`: the receipt for one grant. Stores the granted Attribute Sets, Gameplay Effect handles, Gameplay Ability spec handles, Input Tags, and loose Tags. `TakeAwayFromAbilitySystem()` revokes the grant. Grants can share an Attribute Set or an active Gameplay Effect handle. The shared item stays until the last grant that holds it is revoked.

### Attributes & the Attribute Set Initter

- `UDanzmannAttributeSet` (`UAttributeSet`): thin base for all Attribute Sets. Ships three concrete sets:
  - `UDanzmannAttributeSet_Health`: `Health`, `MaxHealth`, and a `Damage` meta-Attribute. `PostGameplayEffectExecute()` consumes `Damage` into `Health`; an `OnHealthDepleted` delegate fires once (authoritative, one-shot) when Health first hits zero, for death side-effects;
  - `UDanzmannAttributeSet_Mana`: `Mana`, `MaxMana`;
  - `UDanzmannAttributeSet_Movement`: `MovementSpeedMultiplier`, `Stamina`, `MaxStamina`. `MovementSpeedMultiplier` is read by `UDanzmannMoverComponent` (from [`DanzmannMovement`](https://github.com/iVcente/DanzmannMovement)) at runtime -- the seam between abilities and movement.
- `FDanzmannAttributeSetInitter` (`FAttributeSetInitter`): replaces the engine initter. Curve Table rows are keyed `GroupName.AttributeSetClassName.AttributeName` and columns are Levels (starting at 1). The ASC's `Group` (defaults to the owner class name) and `Level` select the row/column; a missing Group falls back to `Default`, and missing Levels interpolate per the Curve Table's mode. Bundle `OverridenAttributesValues` take priority over table values.

### Gameplay Abilities & Effects

- `UDanzmannGameplayAbility` (`UGameplayAbility`): base for all abilities. Adds first-class cooldown authoring -- a `CooldownDuration` (`FScalableFloat`) and `CooldownGameplayTags` drive `GetCooldownTags()`/`ApplyCooldown()` without a per-ability cooldown GE asset;
- `UDanzmannGameplayEffect` (`UGameplayEffect`): thin base for all effects;
- `UDanzmannGameplayEffect_Cooldown` (`UDanzmannGameplayEffect`): the generic cooldown effect applied by `UDanzmannGameplayAbility`. `ConfigureCooldown()` wires the shared duration (via the `GameplayParameter.CooldownDuration` SetByCaller magnitude) and asset Tag so every subclass inherits it.

### Gameplay Tags

Native Tags declared in the `Danzmann::GameplayTags` namespace:
- Gameplay Cues: `GameplayCue.DamageApplied`, `GameplayCue.DamageCaused`;
- Gameplay Effect labels: `GameplayEffect.Type.Cooldown`;
- SetByCaller parameters: `GameplayParameter.CooldownDuration`, `GameplayParameter.Damage`.

### Async actions (Blueprint)

- `WaitAbilitySystemComponentInitialization()`: latent node that fires when the ASC reports initialized (or immediately if it already is);
- `ListenForAbilitySystemComponentAttributesUpdates()`: subscribes to a set of `FGameplayAttribute`s and broadcasts `(Attribute, OldValue, NewValue)` on every change -- handy for HUD bindings.

### Ability System Globals & Editor

- `UDanzmannAbilitySystemGlobals` (`UAbilitySystemGlobals`): installs `FDanzmannAttributeSetInitter` (via `AllocAttributeSetInitter()`), exposes `GetAbilitySystemComponentFromPawnOrPlayerState(Pawn)` (checks the Pawn, then its Player State), and `ReloadAttributeSetInitterData()` to pick up Curve Table edits without an Editor restart;
- `DanzmannAbilitiesEditor` module: hooks `PreBeginPIE` to call `ReloadAttributeSetInitterData()`, so tweaking the Curve Tables and pressing Play uses the new values immediately.

## Usage

```cpp
// 1. Initialize the ASC on both server and client (e.g., from the Pawn or its Player State).
//    Owner persists GAS state; Avatar is the physical actor being acted on.
void AMyPawn::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);
    AbilitySystemComponent->Initialize(/* Owner */ this, /* Avatar */ this);
}

// 2. Grant a Gameplay Bundle once the ASC is live (server authority).
AbilitySystemComponent->OnInitialization(
    FSimpleMulticastDelegate::FDelegate::CreateWeakLambda(
        this, 
        [this]
        {
            if (HasAuthority())
            {
                AbilitySystemComponent->GrantGameplayBundle(MyGameplayBundle);
            }
        }
    )
);

// In practice you rarely call GrantGameplayBundle() by hand -- list the bundles on a
// UDanzmannPawnDefinition and UDanzmannPawnInitializationComponent (DanzmannExperiences) initializes
// the ASC and grants/revokes them, which replaces steps 1 and 2.

// 3. Bind Gameplay Ability inputs in data. The ASC implements IDanzmannInputBinderInterface,
//    so DanzmannInput's apply pipeline calls BindInputActions() automatically on possession --
//    just list the input Tags under the active profile's GameplayAbilityInputActions, and set
//    each granted ability's InputGameplayTag to the matching Tag.

// 4. React to Attribute changes in Blueprint via the async nodes
//    (ListenForAbilitySystemComponentAttributesUpdates / WaitAbilitySystemComponentInitialization),
//    or in C++ subscribe to the ASC's attribute change delegates directly.
```

Authoring Attribute defaults: add a Curve Table to `Global Attribute Set Defaults Table Names`, with rows like `Default.DanzmannAttributeSet_Health.MaxHealth` (and optional per-Group rows such as `MyCharacter.DanzmannAttributeSet_Health.MaxHealth`) and one column per Level. The ASC's Group/Level pick the value; a Gameplay Bundle's `OverridenAttributesValues` can override any of them.

## Grant flow at a glance

```
AMyPawn::PossessedBy()                          -> ASC->Initialize(Owner, Avatar)  [server + client]
  └─ bInitialized replicates                     -> OnInitialization() / WaitAbilitySystemComponentInitialization() fires
UDanzmannPawnInitializationComponent              -> ASC->GrantGameplayBundle(Bundle)  [server]
  └─ Bundle->GrantToAbilitySystemComponent()
       ├─ add Attribute Sets                      -> initialized via FDanzmannAttributeSetInitter (Group + Level + Curve Tables)
       ├─ apply Gameplay Effects (class + level)
       ├─ give Gameplay Abilities (+ InputGameplayTag, bActivateImmediately)
       ├─ add replicated loose Gameplay Tags
       └─ apply OverridenAttributesValues (win over Curve Tables)
            └─ FDanzmannGameplayBundle_GrantedHandles stored on the ASC, keyed by grant ID
DanzmannInput apply scan                          -> ASC->BindInputActions() binds GameplayAbilityInputActions (pressed/released -> GAS)
teardown                                          -> ASC->RevokeGameplayBundle(Id) -> GrantedHandles.TakeAwayFromAbilitySystem()
```

---

Part of the Danzmann plugin suite. See also [`DanzmannExperiences`](https://github.com/iVcente/DanzmannExperiences), [`DanzmannInput`](https://github.com/iVcente/DanzmannInput), and [`DanzmannMovement`](https://github.com/iVcente/DanzmannMovement).
