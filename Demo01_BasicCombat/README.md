# Demo01：Basic Combat —— GAS 基础战斗

> 本 Demo 是 **UEGASTutorial（UE 5.8.4）** 系列的第一课。通过一个完整的近战竞技场战斗场景，让你亲手走通 **ASC → AttributeSet → GameplayEffect → Meta Attribute → GameplayAbility → Tag → HUD** 的完整 GAS 核心闭环。

---

## 1. 项目简介

`Demo01_BasicCombat` 是一个独立的 Unreal Engine 5.8.4 C++ 工程，实现了一个小型 3D 近战竞技场战斗 Demo。玩家与 3 名敌方训练袭击者（Training Raiders）使用**同一套 GAS 能力与效果管线**进行近战交锋，生命值归零触发死亡状态并驱动胜负判定与重开循环。

## 2. 完整玩法

- **场景**：带围墙、光照、出生点与 3 名敌方袭击者的 3D 战斗竞技场（`Content/Maps/Map_Demo01.umap`）。
- **操作**：
  - `WASD` 移动、`鼠标` 旋转视角、`Space` 跳跃
  - `鼠标左键 / J` 释放近战攻击技能（`UGA_BasicMeleeAttack`）
  - `R` 随时重开或胜负后重新挑战
  - `~` 打开控制台输入 `showdebug abilitysystem` 实时观察 GAS 状态
- **战斗循环**：敌人发现玩家后自动靠近并释放 `UGA_BasicMeleeAttack`；玩家躲避或抢先挥砍，每次命中都会通过 `UGE_BasicDamage` 写入 `IncomingDamage` 扣血并触发受击闪白；击杀全部 3 名敌人判定 **VICTORY**，玩家 HP 归零判定 **DEFEAT**。

## 3. 学习目标

完成本 Demo 后，你将掌握：
1. 如何在 UE 5.8 C++ 工程中启用 `GameplayAbilities` 插件并配置模块依赖。
2. 如何正确在角色上挂载 `UAbilitySystemComponent`、实现 `IAbilitySystemInterface` 并调用 `InitAbilityActorInfo`。
3. 如何设计 `UAttributeSet`，理解 **真实属性（Health/MaxHealth/AttackPower）** 与 **Meta Attribute（IncomingDamage）** 的区别。
4. 如何使用 `Instant` / `Infinite` `UGameplayEffect` 及 UE 5.8 现代 `UTargetTagsGameplayEffectComponent` 初始化属性、造成伤害与施加死亡状态。
5. 如何编写并激活一个真实的 `UGameplayAbility`，用 `ActivationOwnedTags` / `ActivationBlockedTags` 控制攻击态与死亡阻断。
6. 如何基于属性变更委派和 `AHUD` 构建实时可视化调试面板。

## 4. 本 Demo 新增的 GAS 知识点

- `UAbilitySystemComponent`（ASC）创建与 `InitAbilityActorInfo(Owner, Avatar)`
- `IAbilitySystemInterface` 解耦查询接口
- `UAttributeSet` 与 `ATTRIBUTE_ACCESSORS` 宏
- `PreAttributeChange` 钳制与 `PostGameplayEffectExecute` 集中伤害结算
- **Meta Attribute（`IncomingDamage`）** 架构模式
- `Instant` GameplayEffect + `SetByCaller` 动态数值注入（`UGE_InitAttributes`、`UGE_BasicDamage`）
- `Infinite` GameplayEffect + UE 5.8 `UTargetTagsGameplayEffectComponent`（`UGE_DeadState`）
- `UGameplayAbility`（UE 5.8 `SetAssetTags`、`CommitAbility`、`UAbilityTask_WaitDelay`、`EndAbility`）
- Native GameplayTags（`UE_DEFINE_GAMEPLAY_TAG`）与 `DefaultGameplayTags.ini`
- `ExecuteGameplayCue` 触发命中反馈钩子

## 5. 前置知识

- 基本的 Unreal Engine 5 C++ 工程结构（`UCLASS`、`UPROPERTY`、`ACharacter`、`AGameModeBase`）。
- 了解 Enhanced Input 的 `UInputAction` 与 `UInputMappingContext` 基本概念。

## 6. 项目结构

```text
Demo01_BasicCombat/
├── Demo01_BasicCombat.uproject
├── README.md
├── Config/
│   ├── DefaultEngine.ini               # 默认地图、GameMode、AbilitySystemGlobals
│   ├── DefaultGame.ini
│   ├── DefaultGameplayTags.ini         # GameplayTag 配置注册
│   └── DefaultInput.ini                # Enhanced Input 默认输入类
├── Scripts/
│   └── GenerateAssets.py               # UE 5.8 Editor Python 自动生成地图与资产脚本
├── Content/
│   ├── Input/                          # IA_Move, IA_Look, IA_Jump, IA_BasicAttack, IA_Restart, IMC_Demo01
│   ├── Blueprints/                     # BP_PlayerCharacter, BP_EnemyCharacter, BP_BasicCombatGameMode
│   └── Maps/Map_Demo01.umap            # 3D 战斗竞技场地图
└── Source/
    ├── Demo01_BasicCombat.Target.cs
    ├── Demo01_BasicCombatEditor.Target.cs
    └── Demo01_BasicCombat/
        ├── Demo01_BasicCombat.Build.cs
        ├── Public/
        │   ├── Demo01_BasicCombat.h
        │   ├── Core/
        │   │   ├── BasicCombatGameplayTags.h
        │   │   ├── BasicCombatGameMode.h
        │   │   └── BasicCombatPlayerController.h
        │   ├── Characters/
        │   │   ├── BasicCombatCharacterBase.h
        │   │   ├── BasicCombatPlayerCharacter.h
        │   │   └── BasicCombatEnemyCharacter.h
        │   ├── GAS/
        │   │   ├── Attributes/BasicCombatAttributeSet.h
        │   │   ├── Abilities/GA_BasicMeleeAttack.h
        │   │   └── Effects/
        │   │       ├── GE_InitAttributes.h
        │   │       ├── GE_BasicDamage.h
        │   │       └── GE_DeadState.h
        │   └── UI/BasicCombatHUD.h
        └── Private/
            ├── ...（对应实现）
            └── Tests/Demo01AutomationTests.cpp
```

### 系统架构图

```mermaid
flowchart TB
    subgraph Core["核心框架"]
        GM["ABasicCombatGameMode<br/>敌人追踪 / 胜负状态 / 日志"]
        HUD["ABasicCombatHUD<br/>血条 / OwnedTags / 实时日志"]
    end

    subgraph Character["角色层 (IAbilitySystemInterface)"]
        BASE["ABasicCombatCharacterBase<br/>拥有 ASC + AttributeSet + 视觉反馈"]
        PLAYER["ABasicCombatPlayerCharacter<br/>EnhancedInput + 相机"]
        ENEMY["ABasicCombatEnemyCharacter<br/>Timer AI 追击与攻击"]
        BASE --> PLAYER
        BASE --> ENEMY
    end

    subgraph GAS["GAS 核心层"]
        ASC["UAbilitySystemComponent"]
        AS["UBasicCombatAttributeSet<br/>Health / MaxHealth / AttackPower / IncomingDamage"]
        GA["UGA_BasicMeleeAttack<br/>球形挥砍检测 + WaitDelay 收招"]
        GE_INIT["UGE_InitAttributes (Instant)"]
        GE_DMG["UGE_BasicDamage (Instant, SetByCaller)"]
        GE_DEAD["UGE_DeadState (Infinite, State.Dead)"]
    end

    BASE --> ASC
    BASE --> AS
    ASC --> GA
    ASC --> GE_INIT
    GA -->|"ApplyGameplayEffectSpecToTarget"| GE_DMG
    GE_DMG -->|"写入 IncomingDamage"| AS
    AS -->|"OnOutOfHealth"| BASE
    BASE -->|"ApplyGameplayEffectSpecToSelf"| GE_DEAD
    BASE -->|"NotifyCharacterDied"| GM
    HUD -.->|"读取属性与标签"| ASC
    HUD -.->|"读取胜负与日志"| GM
```

## 7. 核心类职责

| 类名 | 父类 | 核心职责 |
|------|------|----------|
| `UBasicCombatAttributeSet` | `UAttributeSet` | 定义 `Health`、`MaxHealth`、`AttackPower` 与 Meta Attribute `IncomingDamage`；统一在 `PostGameplayEffectExecute` 中完成扣血、钳制与 `OnOutOfHealth` 广播 |
| `UGE_InitAttributes` | `UGameplayEffect` | Instant GE，通过 `SetByCaller`（`Data.Init.MaxHealth`、`Data.Init.AttackPower`）初始化角色属性 |
| `UGE_BasicDamage` | `UGameplayEffect` | Instant GE，将 `SetByCaller(Data.Damage)` 加到目标的 `IncomingDamage` 属性上 |
| `UGE_DeadState` | `UGameplayEffect` | Infinite GE，通过 UE 5.8 `UTargetTagsGameplayEffectComponent` 为目标授予 `State.Dead` |
| `UGA_BasicMeleeAttack` | `UGameplayAbility` | 读取 `AttackPower`、前方球形范围检测敌对目标、构造并应用 `UGE_BasicDamage`、触发 `GameplayCue.Combat.Hit`，并通过 `UAbilityTask_WaitDelay` 维持 0.35s 挥砍状态 |
| `ABasicCombatCharacterBase` | `ACharacter` | 挂载 ASC/AS、执行初始化、监听属性变化与死亡事件、管理武器挥砍与受击闪白反馈 |
| `ABasicCombatPlayerCharacter` | `ABasicCombatCharacterBase` | 绑定第三人称相机与 Enhanced Input，将攻击输入转为 `TryActivateAbilitiesByTag(Ability.Attack.Melee)` |
| `ABasicCombatEnemyCharacter` | `ABasicCombatCharacterBase` | 使用 `FTimerManager`（非 Tick）追击玩家并复用同一个 `UGA_BasicMeleeAttack` 发起攻击 |
| `ABasicCombatGameMode` | `AGameModeBase` | 统计场上敌人存活数量，驱动 `InProgress` → `Victory` / `Defeat` 与重开流程 |
| `ABasicCombatHUD` | `AHUD` | 绘制玩家血条、Owned GameplayTags、实时 GAS 事件日志、敌人头顶血条与胜负横幅 |

## 8. 重要代码解析

### 8.1 Meta Attribute：`IncomingDamage` 的集中结算（`BasicCombatAttributeSet.cpp`）

为什么不让 `UGE_BasicDamage` 直接修改 `Health`？因为直接修改 `Health` 会让护盾吸收、护甲减伤、受击日志、死亡判定分散在各个技能里。使用 `IncomingDamage` 作为入口后，**所有伤害来源都统一汇入同一个出口**：

```cpp
if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
{
    const float LocalDamageDone = GetIncomingDamage();
    SetIncomingDamage(0.f); // Meta Attribute 用完必须立即清零

    if (LocalDamageDone > 0.f)
    {
        const float OldHealth = GetHealth();
        const float NewHealth = FMath::Clamp(OldHealth - LocalDamageDone, 0.f, GetMaxHealth());
        SetHealth(NewHealth);

        OnDamageTaken.Broadcast(InstigatorActor, LocalDamageDone, NewHealth);

        if (NewHealth <= 0.f && !bOutOfHealthBroadcasted)
        {
            bOutOfHealthBroadcasted = true;
            OnOutOfHealth.Broadcast(InstigatorActor);
        }
    }
}
```

### 8.2 UE 5.8 现代 `UGameplayEffectComponent` 授予 Tag（`GE_DeadState.cpp`）

UE 5.3+ 开始弃用了旧版 `InheritableOwnedTagsContainer`，UE 5.8 中在 C++ `UGameplayEffect` 构造函数里必须通过 `CreateDefaultSubobject` 创建组件并加入 `GEComponents`（注意：`FindOrAddComponent` 内部使用 `NewObject(..., NAME_None)`，仅适用于运行时动态创建 GE，在 CDO 构造函数中调用会触发断言）：

```cpp
UGE_DeadState::UGE_DeadState()
{
    DurationPolicy = EGameplayEffectDurationType::Infinite;

    UTargetTagsGameplayEffectComponent* TargetTagsComponent =
        CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("TargetTagsComponent"));
    GEComponents.Add(TargetTagsComponent);

    FInheritedTagContainer TagChanges;
    TagChanges.Added.AddTag(Demo01Tags::State_Dead);
    TargetTagsComponent->SetAndApplyTargetTagChanges(TagChanges);
}
```

### 8.3 Ability 使用 UE 5.8 `SetAssetTags` 与 `SetByCaller` 传递动态伤害（`GA_BasicMeleeAttack.cpp`）

```cpp
FGameplayTagContainer AssetTags;
AssetTags.AddTag(Demo01Tags::Ability_Attack_Melee);
SetAssetTags(AssetTags); // UE 5.5+ 替代已弃用的 AbilityTags 直接修改

ActivationOwnedTags.AddTag(Demo01Tags::State_Attacking);
ActivationBlockedTags.AddTag(Demo01Tags::State_Dead);
ActivationBlockedTags.AddTag(Demo01Tags::State_Attacking);
```

命中时通过 `MakeOutgoingSpec` + `SetSetByCallerMagnitude` 注入攻击者实时的 `AttackPower`：

```cpp
FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(DamageEffectClass, GetAbilityLevel(), EffectContext);
SpecHandle.Data->SetSetByCallerMagnitude(Demo01Tags::Data_Damage, DamageValue);
SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
```

## 9. Ability 激活流程

```mermaid
sequenceDiagram
    participant Input as EnhancedInput / EnemyAI
    participant ASC as Attacker ASC
    participant GA as UGA_BasicMeleeAttack
    participant Task as UAbilityTask_WaitDelay
    participant TargetASC as Target ASC
    participant TargetAS as Target AttributeSet

    Input->>ASC: TryActivateAbilitiesByTag(Ability.Attack.Melee)
    ASC->>GA: CanActivateAbility() 检查 State.Dead / State.Attacking
    alt 满足条件
        ASC->>GA: ActivateAbility()
        GA->>ASC: CommitAbility() + 授予 State.Attacking
        GA->>GA: 球形范围检测敌对 Pawn
        GA->>TargetASC: ApplyGameplayEffectSpecToTarget(UGE_BasicDamage, Data.Damage=AttackPower)
        TargetASC->>TargetAS: PostGameplayEffectExecute(IncomingDamage)
        TargetAS->>TargetAS: 扣减并钳制 Health，清零 IncomingDamage
        GA->>TargetASC: ExecuteGameplayCue(GameplayCue.Combat.Hit)
        GA->>Task: WaitDelay(0.35s)
        Task-->>GA: OnFinish()
        GA->>ASC: EndAbility() + 移除 State.Attacking
    else 被 Tag 阻塞
        ASC-->>Input: 返回 false（拒绝激活）
    end
```

## 10. Gameplay Effect 应用流程

1. **属性初始化阶段**：角色 `InitializeAbilitySystem()` 构造 `UGE_InitAttributes` 的 Spec，写入 `Data.Init.MaxHealth` 与 `Data.Init.AttackPower`，通过 `ApplyGameplayEffectSpecToSelf` 一次性完成初始数值赋值。
2. **伤害结算阶段**：`UGA_BasicMeleeAttack` 从自身 ASC 读取 `AttackPower`，构造 `UGE_BasicDamage` Spec，写入 `Data.Damage`，应用到目标 ASC。
3. **死亡状态阶段**：目标 `AttributeSet` 广播 `OnOutOfHealth` → 角色取消所有活跃 Ability → 对自身应用 `UGE_DeadState`（Infinite GE），永久持有 `State.Dead`，自动阻断后续一切攻击激活。

## 11. Attribute 变化流程

1. `UGE_BasicDamage` 作为 `Instant` GE 修改目标 `IncomingDamage` 的 BaseValue。
2. `PreAttributeChange` 对即将写入的数值做合法范围保护（例如 `Health ∈ [0, MaxHealth]`）。
3. `PostGameplayEffectExecute` 拦截 `IncomingDamage`，读取后立即归零，并将实际扣血写入 `Health`。
4. ASC 自动触发 `GetGameplayAttributeValueChangeDelegate(Health)`，通知角色执行受击闪白（`TriggerHitFlash`）。
5. 若 `Health <= 0`，广播 `OnOutOfHealth` 触发死亡闭环。

## 12. Gameplay Tag 设计

| Gameplay Tag | 类别 | 作用 |
|--------------|------|------|
| `Ability.Attack.Melee` | Ability 标识 | 标识基础近战攻击能力，供 `TryActivateAbilitiesByTag` 触发 |
| `Data.Damage` | SetByCaller 数据键 | 将攻击者 `AttackPower` 动态传入 `UGE_BasicDamage` |
| `Data.Init.MaxHealth` | SetByCaller 数据键 | 角色初始化时传入最大生命值 |
| `Data.Init.AttackPower` | SetByCaller 数据键 | 角色初始化时传入基础攻击力 |
| `State.Attacking` | 运行时状态 | `UGA_BasicMeleeAttack` 激活期间自动持有，防止连点重复叠加挥砍 |
| `State.Dead` | 持久状态 | 由 `UGE_DeadState` 授予，阻断死亡角色再次发动技能 |
| `GameplayCue.Combat.Hit` | 表现 Cue | 命中时触发的表现事件标签 |

## 13. GAS 运行机制解析

- **Owner 与 Avatar 分离**：本 Demo 为单机模式，因此 `InitAbilityActorInfo(this, this)` 将 Owner 与 Avatar 都设为角色本身；到 Demo07 联机时你会看到把 Owner 迁往 `APlayerState` 的演进。
- **数据与逻辑解耦**：`UGA_BasicMeleeAttack` 完全不需要知道目标是不是敌人子类、有没有护盾或血量变量叫什么，它只通过 `UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor)` 投递一个 `UGE_BasicDamage` Spec。
- **状态驱动阻断**：死亡后不能攻击、挥砍中不能再次挥砍，没有在 Character 里写任何 `if (bIsDead || bIsAttacking)` 标志位判断，全部由 GAS 的 `ActivationOwnedTags` 和 `ActivationBlockedTags` 自动保证一致性。

## 14. 为什么采用这种架构

- **玩家与敌人共享同一套战斗基类与技能**：证明 GAS 能力是“角色无关、可复用的行为单元”，敌人和玩家用同一份 `UGA_BasicMeleeAttack` 即可自然融入战斗系统。
- **教学与实战兼顾**：
  - *教学简化*：使用引擎内置几何体和 `AHUD` Canvas，让你无需翻阅复杂动画蓝图/UMG 就能直接看到每一次 GA/GE/Tag/Attribute 的实时运转；
  - *实战对齐*：严格采用 Meta Attribute（`IncomingDamage`）、SetByCaller、UE 5.8 `UGameplayEffectComponent`、`NativeGameplayTags` 与事件委派，完全符合中大型 UE5 项目规范。

## 15. 如果不用 GAS 会怎么实现

若采用传统 UE `TakeDamage` + 角色布尔变量方式：
- Character 类中会迅速膨胀出 `bIsAttacking`、`bIsDead`、`AttackCooldownTimer`、`CurrentHealth`、`MaxHealth`、`AttackDamage` 等强耦合状态；
- 每次新增新状态（如眩晕、冰冻、沉默）都必须在 `Attack()`、`Jump()`、`Move()` 里四处补 `if (!bIsStunned && !bIsFrozen && ...)`；
- 伤害管线、UI 监听、联机同步与 Buff 叠层都需要手工编写大量胶水代码。
GAS 把这些横切关注点统一收敛为 **Attribute + Effect + Tag + Ability** 四个正交抽象。

## 16. UE 编辑器运行方法

1. 确保已安装 **Unreal Engine 5.8.4** 与 Visual Studio 2022。
2. 双击 `Demo01_BasicCombat/Demo01_BasicCombat.uproject`（或先用命令行编译 Editor 目标）。
3. 编辑器打开后自动加载 `/Game/Maps/Map_Demo01`。
4. 点击 **Play（Alt + P）** 开始战斗：
   - 靠近红色敌人按 **鼠标左键** 或 **J** 攻击；
   - 观察左上角 **Live GAS Pipeline Log** 中 `[GA] -> [GE->AS] -> [DEATH] -> [MATCH]` 的实时流转；
   - 按 `~` 输入 `showdebug abilitysystem` 观察 `Health`、`AttackPower` 与 `State.Attacking` Tag 的实时跳变。

## 17. 测试与验证方法

### 命令行编译
```powershell
& "E:\UE_5.8\Engine\Build\BatchFiles\Build.bat" Demo01_BasicCombatEditor Win64 Development -Project="e:\Dev\UEGASTutorial\Demo01_BasicCombat\Demo01_BasicCombat.uproject" -WaitMutex -FromMsBuild
```

### 运行 UE 5.8 自动化验收测试
```powershell
& "E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "e:\Dev\UEGASTutorial\Demo01_BasicCombat\Demo01_BasicCombat.uproject" -ExecCmds="Automation RunTests UEGASTutorial.Demo01; Quit" -unattended -nop4 -nosplash -NullRHI -TestExit="Automation Test Queue Empty"
```

内置自动化测试包含：
- `UEGASTutorial.Demo01.GASCorePipeline`：验证 ASC/AS 初始化、近战 GA 激活、`State.Attacking` 持有与重入阻断、`IncomingDamage` 扣血与清零、连续攻击致死、`State.Dead` 授予与死后攻击阻断。
- `UEGASTutorial.Demo01.FullCombatLoop`：验证竞技场 3 名敌人生成、全部通过 GAS 伤害击杀后 `GameMode` 正确进入 `Victory` 状态。

### 关键 Gameplay 交互流程图

```mermaid
flowchart TD
    START["进入 Map_Demo01<br/>玩家与 3 名 Raider 生成并初始化 ASC/AS"] --> LOOP{"战斗进行中<br/>MatchState == InProgress"}
    LOOP -->|"玩家按 LMB / J"| P_ATK["激活 UGA_BasicMeleeAttack"]
    LOOP -->|"敌人 Timer 追击至射程"| E_ATK["激活 UGA_BasicMeleeAttack"]
    P_ATK --> GE["应用 UGE_BasicDamage (SetByCaller)"]
    E_ATK --> GE
    GE --> AS["PostGameplayEffectExecute<br/>IncomingDamage -> 扣减 Health"]
    AS -->|"HP > 0"| FLASH["受击闪白 + 更新 HUD 日志"] --> LOOP
    AS -->|"HP == 0"| DEAD["CancelAllAbilities + 应用 UGE_DeadState (State.Dead)"]
    DEAD -->|"死亡者是玩家"| DEFEAT["MatchState = Defeat<br/>显示失败横幅"]
    DEAD -->|"全部 3 名敌人死亡"| VICTORY["MatchState = Victory<br/>显示胜利横幅"]
    DEAD -->|"仍有敌人存活"| LOOP
    DEFEAT -->|"按 R"| RESTART["OpenLevel 重开战斗"]
    VICTORY -->|"按 R"| RESTART
```

## 18. 常见问题

1. **按左键无法攻击？**
   - 检查角色是否处于 `State.Attacking`（0.35s 挥砍恢复中）或 `State.Dead`；可在控制台执行 `showdebug abilitysystem` 确认当前 Owned Tags。
2. **`AbilityTags` 编译报弃用警告？**
   - UE 5.5+ 已弃用直接访问 `UGameplayAbility::AbilityTags`，本工程使用 UE 5.8 标准的 `SetAssetTags(...)` 与 `GetAssetTags()`。
3. **修改 `IncomingDamage` 后为什么要在 `PostGameplayEffectExecute` 中归零？**
   - 因为 `IncomingDamage` 是 Instant GE 累加写入的 Meta Attribute，如果不归零，下次读取或调试面板中会残留旧值，甚至在未来逻辑中造成二次结算。
4. **为什么在 C++ `UGameplayEffect` 构造函数里不能调用 `FindOrAddComponent<UTargetTagsGameplayEffectComponent>()`？**
   - UE 5.8 中 `FindOrAddComponent` 内部使用 `NewObject(..., NAME_None)`，在 UObject 构造函数（CDO 初始化阶段）会触发致命断言 `NewObject with empty name can't be used to create default subobjects`；构造函数中必须使用 `CreateDefaultSubobject<T>(TEXT("..."))` 并手动 `GEComponents.Add(...)`。

## 19. 本 Demo 学习总结

在本 Demo 中，我们零外部依赖构建了一个完整的 UE 5.8 GAS 战斗闭环，亲手实践了 **ASC 初始化、AttributeSet + Meta Attribute、Instant/Infinite GE、SetByCaller、UE 5.8 `UTargetTagsGameplayEffectComponent`、基础 GA 生命周期与死亡状态阻断**。

## 20. 下一阶段学习方向

在 **[Demo02_AbilityCostCooldown](../Demo02_AbilityCostCooldown/)** 中，我们将引入多主动技能、法力/耐力资源消耗（Cost GE）、冷却系统（Cooldown GE + Tag）、技能取消（CancelAbility）与基于 GameplayTag 的 Enhanced Input 技能路由。
