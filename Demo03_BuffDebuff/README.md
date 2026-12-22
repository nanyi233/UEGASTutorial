# Demo03：Buff & Debuff —— 状态效果系统

> **UEGASTutorial（UE 5.8.4）第三课**。系统演练 GAS 中全部四种 GameplayEffect 生命周期（`Instant` / `HasDuration` / `Infinite` / `Periodic`）、UE 5.8 组件化 GE（`AssetTags` / `TargetTags` / `Immunity` / `RemoveOther`）、叠层规则（Stacking）、护盾优先吸收与 `GameplayCue` 反馈系统。

---

## 1. 项目简介

`Demo03_BuffDebuff` 是独立的 UE 5.8.4 C++ 工程。玩家扮演炼金战士（Alchemist），在竞技场对抗 3 名毒液守卫（Venom Wardens）。双方都会施加可叠加的中毒 DoT、冰霜减速、奥术护盾、狂暴增益、debuff 净化与 debuff 免疫，要求玩家利用 Buff/Debuff 组合与免疫时机赢得战斗。

## 2. 完整玩法

| 按键 | 技能 | 核心 GAS 效果 |
|------|------|---------------|
| `LMB / 1` | **Poison Strike（毒刃斩）** | `Instant` 伤害 + 施加可叠加至 5 层的 `Periodic` 持续毒伤（6s，每 1s 每层跳 6 伤，刷新持续时间，到期单层衰减） |
| `RMB / 2` | **Frost Slow（寒冰震波）** | 对前方 260cm 敌人施加 5s 减速（`MoveSpeed - 180`），属性委派自动同步 `MaxWalkSpeed` |
| `Q / 3` | **Arcane Shield（奥术护盾+狂暴）** | 立即获得 `+60 Shield`（受击时优先于 HP 吸收）+ 8s `Battle Fury`（`AttackPower + 15`） |
| `E / 4` | **Cleanse & Ward（净化圣盾）** | 瞬间驱散身上全部 `Effect.Debuff`（毒+减速），并获得 4s **Debuff 免疫**（期间任何毒/减速直接被拦截） |
| 被动 | **Infinite Vigor Aura（活力光环）** | 玩家入场自带 `Infinite` GE，永久 `+20 MaxHealth` 并持有 `Status.Buff.Vigor` |
| `R` | **重开战斗** | 胜负后或任意时刻重开 |

## 3. 学习目标

1. 精通 `Instant`、`HasDuration`、`Infinite`、`Periodic` 四种 `UGameplayEffect` 持续策略与属性修改差异。
2. 掌握 UE 5.8 现代堆叠配置（`SetStackingType`、`StackLimitCount`、`StackDurationRefreshPolicy`、`StackExpirationPolicy`）。
3. 掌握 UE 5.8 原生 `UAssetTagsGameplayEffectComponent`、`UTargetTagsGameplayEffectComponent`、`URemoveOtherGameplayEffectComponent`（净化）与 `UImmunityGameplayEffectComponent`（免疫）。
4. 掌握 `UAttributeSet::PostGameplayEffectExecute` 实现 **Shield 优先吸收伤害，溢出再扣 Health**。
5. 掌握属性委派驱动移动速度（`MoveSpeed` → `MaxWalkSpeed`）与 `UGameplayCueNotify_Static` 状态反馈机制。

## 4. 本 Demo 新增的 GAS 知识点

- `Instant` / `HasDuration` / `Infinite` / `Periodic`（`Period`、`bExecutePeriodicEffectOnApplication`）
- GE Stacking（UE 5.7+ `SetStackingType(EGameplayEffectStackingType::AggregateByTarget)`）
- `UAssetTagsGameplayEffectComponent`（为 GE 本身贴上 `Effect.Debuff.*` 标签供查询）
- `URemoveOtherGameplayEffectComponent` + `FGameplayEffectQuery::MakeQuery_MatchAnyEffectTags`（按类别一键净化）
- `UImmunityGameplayEffectComponent`（拦截指定查询的 GE，使 `WasSuccessfullyApplied() == false`）
- `UGameplayCueNotify_Static`（`UGCN_StatusFeedback`）
- `ASC->GetGameplayEffectCount(UGE_Debuff_Poison::StaticClass(), nullptr)` 查询实时层数

## 5. 前置知识

- 已完成 Demo01 与 Demo02，熟悉 ASC、AttributeSet、SetByCaller、Cost/Cooldown 与 Tag 体系。

## 6. 项目结构

```text
Demo03_BuffDebuff/
├── Demo03_BuffDebuff.uproject
├── README.md
├── Config/ (DefaultEngine / DefaultGame / DefaultGameplayTags / DefaultInput)
├── Scripts/GenerateAssets.py
├── Content/ (Input / Blueprints / Maps/Map_Demo03.umap)
└── Source/Demo03_BuffDebuff/
    ├── Public/
    │   ├── Core/ (Demo03GameplayTags, BuffDebuffGameMode)
    │   ├── Characters/ (Base, Player, Enemy)
    │   ├── GAS/
    │   │   ├── Attributes/BuffDebuffAttributeSet.h
    │   │   ├── Effects/Demo03Effects.h
    │   │   ├── Abilities/Demo03Abilities.h
    │   │   └── Cues/GCN_StatusFeedback.h
    │   └── UI/BuffDebuffHUD.h
    └── Private/ (对应实现 + Tests/Demo03AutomationTests.cpp)
```

### 系统架构图

```mermaid
flowchart TB
    subgraph GEs["UE 5.8 组件化 GameplayEffects"]
        VIGOR["UGE_InfiniteAura_Vigor<br/>Infinite (+20 MaxHP)"]
        POISON["UGE_Debuff_Poison<br/>Duration 6s + Periodic 1s + Stack 5<br/>AssetTag: Effect.Debuff.Poison"]
        SLOW["UGE_Debuff_Slow<br/>Duration 5s (-180 MoveSpeed)<br/>AssetTag: Effect.Debuff.Slow"]
        SHIELD["UGE_Buff_ShieldGrant (+60 Shield)<br/>UGE_Buff_BattleFury (+15 ATK, 8s)"]
        CLEANSE["UGE_CleanseDebuffs<br/>URemoveOtherGameplayEffectComponent"]
        IMMUNE["UGE_DebuffImmunity<br/>UImmunityGameplayEffectComponent (4s)"]
    end

    POISON -->|"周期写入 IncomingDamage"| AS["UBuffDebuffAttributeSet<br/>Shield 先吸收 -> 溢出扣 Health"]
    SLOW -->|"修改 MoveSpeed CurrentValue"| MOVE["CharacterMovement->MaxWalkSpeed"]
    CLEANSE -->|"Query: Effect.Debuff"| POISON
    CLEANSE -->|"Query: Effect.Debuff"| SLOW
    IMMUNE -.->|"拦截新施加的 Effect.Debuff"| POISON
    IMMUNE -.->|"拦截新施加的 Effect.Debuff"| SLOW
    POISON -->|"GameplayCue.Status.Poison"| CUE["UGCN_StatusFeedback / 材质闪色"]
```

## 7. 核心类职责

| 类名 | 核心职责 |
|------|----------|
| `UBuffDebuffAttributeSet` | 管理 `Health`/`MaxHealth`/`Shield`/`MaxShield`/`AttackPower`/`MoveSpeed`/`IncomingDamage`，实现护盾优先承伤 |
| `UGE_Debuff_Poison` | 周期性可叠加毒伤（上限 5 层，刷新时长，到期单层衰减） |
| `UGE_Debuff_Slow` | 持续 5 秒降低 `MoveSpeed`，不叠加层数仅刷新时长 |
| `UGE_CleanseDebuffs` | 通过 `URemoveOtherGameplayEffectComponent` 一次性移除所有携带 `Effect.Debuff` 的活跃 GE |
| `UGE_DebuffImmunity` | 通过 `UImmunityGameplayEffectComponent` 在 4 秒内免疫所有携带 `Effect.Debuff` 的传入 GE |
| `UGE_InfiniteAura_Vigor` | 无限期光环 Buff，持续提升 `MaxHealth` |
| `UGCN_StatusFeedback` | `UGameplayCueNotify_Static` 表现处理类，驱动视觉闪色与球形扩散提示 |

## 8. 重要代码解析

### 8.1 UE 5.8 堆叠 + 周期 + 组件化 Tag 配置（`UGE_Debuff_Poison`）

```cpp
DurationPolicy = EGameplayEffectDurationType::HasDuration;
DurationMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(6.0f));
Period = FScalableFloat(1.0f);

SetStackingType(EGameplayEffectStackingType::AggregateByTarget); // UE 5.7+ 标准 API
StackLimitCount = 5;
StackDurationRefreshPolicy = EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication;
StackExpirationPolicy = EGameplayEffectStackingExpirationPolicy::RemoveSingleStackAndRefreshDuration;

UAssetTagsGameplayEffectComponent* AssetTags = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>(TEXT("PoisonAssetTags"));
GEComponents.Add(AssetTags);
FInheritedTagContainer AssetChanges;
AssetChanges.Added.AddTag(Demo03Tags::Effect_Debuff);
AssetChanges.Added.AddTag(Demo03Tags::Effect_Debuff_Poison);
AssetTags->SetAndApplyAssetTagChanges(AssetChanges);
```

### 8.2 净化与免疫（UE 5.8 原生 GE 组件）

```cpp
// 净化：匹配并移除所有 Effect.Debuff
URemoveOtherGameplayEffectComponent* RemoveComp = CreateDefaultSubobject<URemoveOtherGameplayEffectComponent>(TEXT("CleanseRemoveComp"));
GEComponents.Add(RemoveComp);
RemoveComp->RemoveGameplayEffectQueries.Add(
    FGameplayEffectQuery::MakeQuery_MatchAnyEffectTags(FGameplayTagContainer(Demo03Tags::Effect_Debuff)));

// 免疫：拦截所有新施加的 Effect.Debuff
UImmunityGameplayEffectComponent* ImmunityComp = CreateDefaultSubobject<UImmunityGameplayEffectComponent>(TEXT("DebuffImmunityComp"));
GEComponents.Add(ImmunityComp);
ImmunityComp->ImmunityQueries.Add(
    FGameplayEffectQuery::MakeQuery_MatchAnyEffectTags(FGameplayTagContainer(Demo03Tags::Effect_Debuff)));
```

### 8.3 护盾优先吸收逻辑（`BuffDebuffAttributeSet.cpp`）

```cpp
const float CurrentShield = GetShield();
const float Absorbed = FMath::Min(CurrentShield, RawDamage);
const float Overflow = RawDamage - Absorbed;
if (Absorbed > 0.f) { SetShield(CurrentShield - Absorbed); }
SetHealth(FMath::Clamp(GetHealth() - Overflow, 0.f, GetMaxHealth()));
```

## 9. Ability 激活与免疫拦截流程

```mermaid
sequenceDiagram
    participant Enemy as Venom Warden
    participant TargetASC as Player ASC (持有 Status.Buff.Immune)
    participant ImmComp as UImmunityGameplayEffectComponent
    participant AS as AttributeSet

    Enemy->>TargetASC: ApplyGameplayEffectSpecToTarget(UGE_Debuff_Poison)
    TargetASC->>ImmComp: QueryCheck(Effect.Debuff)
    alt 持有免疫 Buff
        ImmComp-->>TargetASC: 拦截！返回 Invalid Handle (WasSuccessfullyApplied == false)
        TargetASC-->>Enemy: 日志显示 [IMMUNE] Resisted Poison!
    else 无免疫
        TargetASC->>TargetASC: 叠加层数 (+1, Max 5) 并刷新 6s 计时
        loop 每 1.0 秒 Periodic Tick
            TargetASC->>AS: IncomingDamage += 6 * Stacks
            AS->>AS: Shield 优先吸收 -> 溢出扣 Health
        end
    end
```

## 10. Gameplay Effect 应用流程

- **Instant GE**（伤害、护盾付与、净化）：立即修改 BaseValue 或触发组件行为，不驻留于 `ActiveGameplayEffects`。
- **Duration GE**（减速、狂暴、免疫）：修改 CurrentValue（或挂载 Tag/组件），到期自动撤销，无需手工还原 `MoveSpeed` 或 `AttackPower`！
- **Periodic Duration GE**（中毒）：驻留期间按 `Period=1.0s` 像 Instant GE 一样周期执行 Modifier，将持续伤害写入 `IncomingDamage`。
- **Infinite GE**（活力光环）：常驻生效直至显式移除。

## 11. Attribute 变化流程

当 `UGE_Debuff_Slow` 施加或到期时，ASC 自动重算 `MoveSpeed` 的 `CurrentValue` 并广播 `GetGameplayAttributeValueChangeDelegate(MoveSpeed)`；角色在 `HandleMoveSpeedChanged` 中一行代码同步 `GetCharacterMovement()->MaxWalkSpeed = Data.NewValue`，**零 Tick 轮询且绝不会出现“减速叠加导致移速永久回不来”的经典 Bug**。

## 12. Gameplay Tag 设计

- **Asset Tags**（描述 GE 是什么）：`Effect.Debuff`、`Effect.Debuff.Poison`、`Effect.Debuff.Slow`、`Effect.Buff`
- **Target Granted Tags**（描述角色处于什么状态）：`Status.Debuff.Poison`、`Status.Debuff.Slow`、`Status.Buff.Shielded`、`Status.Buff.Fury`、`Status.Buff.Immune`、`Status.Buff.Vigor`
- **GameplayCue Tags**：`GameplayCue.Status.Poison` / `Slow` / `Shield` / `Cleanse`

> 区分 **Asset Tag** 与 **Target Granted Tag** 是 GAS 进阶分水岭：净化与免疫通常按 GE 的 **Asset Tag**（`Effect.Debuff`）过滤，从而一条规则覆盖未来新增的所有减益！

## 13. GAS 运行机制解析

GAS 的 `Aggregator` 会在每个属性下维护独立的 Modifier 列表：任何 `Duration`/`Infinite` GE 撤销时，Aggregator 自动重算 CurrentValue，彻底消灭传统项目里“加减速先后过期导致移速错乱”的隐患。

## 14. 为什么采用这种架构

将免疫、净化、叠层全部收敛进 `UGameplayEffect` 数据资产/组件，而不是在 `Character::ApplyBuff()` 里堆 `switch (BuffType)`，使策划和程序可以自由组合新状态而不修改伤害与移动代码。

## 15. 如果不用 GAS 会怎么实现

传统实现需要自己写 `FBuffInstance` 结构体、`TArray<FBuffInstance>` 管理器、在 `Tick()` 中遍历刷新/衰减/层数计算、单独维护移速乘区避免浮点数漂移、以及在每个 Debuff 入口手工写免疫与驱散判断。

## 16. UE 编辑器运行方法

1. 使用 **UE 5.8.4** 打开 `Demo03_BuffDebuff/Demo03_BuffDebuff.uproject`，按 **Alt + P** 进入 `/Game/Maps/Map_Demo03`。
2. 连续按 **LMB** 对敌人叠加 5 层毒伤，观察敌人头顶 `Psn:x5` 与周期掉血；
3. 按 **RMB** 减速敌人；按 **Q** 套盾+狂暴；中毒后按 **E** 瞬间净化并免疫敌人毒刃。

## 17. 测试与验证方法

```powershell
& "E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "e:\Dev\UEGASTutorial\Demo03_BuffDebuff\Demo03_BuffDebuff.uproject" -ExecCmds="Automation RunTests UEGASTutorial.Demo03; Quit" -unattended -nop4 -nosplash -NullRHI -TestExit="Automation Test Queue Empty"
```

### 关键状态交互流程图

```mermaid
flowchart TD
    HIT["受到敌方 PoisonStrike + FrostSlow"] --> DEBUFFED["持有 Status.Debuff.Poison + Status.Debuff.Slow<br/>MoveSpeed 500 -> 320, 每秒周期掉血"]
    DEBUFFED -->|"按 Q 释放 ArcaneShield"| SHIELDED["Shield +60, ATK +15<br/>毒伤优先扣除 Shield"]
    DEBUFFED -->|"按 E 释放 CleanseWard"| CLEANSED["RemoveOtherGE 瞬间清除全部 Effect.Debuff<br/>MoveSpeed 自动恢复 500"]
    CLEANSED --> IMM["ImmunityGE 生效 4.0s (Status.Buff.Immune)"]
    IMM -->|"敌方再次施加 Poison/Slow"| BLOCKED["UImmunityGameplayEffectComponent 拦截<br/>WasSuccessfullyApplied == false"]
```

## 18. 常见问题

1. **为什么 `UGE_Debuff_Poison` 叠到 5 层后继续施加不再增加层数？**
   - 因为配置了 `StackLimitCount = 5` 与 `StackDurationRefreshPolicy = RefreshOnSuccessfulApplication`，满层后仅刷新 6 秒持续时间。
2. **为什么净化用的是 `MakeQuery_MatchAnyEffectTags` 而不是 `MatchAnyOwningTags`？**
   - `EffectTags` 匹配 GE 自身的 Asset Tags（`Effect.Debuff`），即使某个 Debuff 没有授予 `Status.*` Tag 也能被准确净化。
3. **为什么 UE 5.8.4 中调用 `SetStackingType()` 会出现 LNK2019 链接错误？**
   - UE 5.8.4 引擎头文件 `GameplayEffect.h` 中 `SetStackingType()` 遗漏了 `UE_API`（`GAMEPLAYABILITIES_API`）导出宏，外部游戏模块调用会导致无法解析符号；在 C++ 构造函数中需使用 `PRAGMA_DISABLE_DEPRECATION_WARNINGS` 包裹直接对 `StackingType` 赋值。

## 19. 本 Demo 学习总结

本 Demo 完整落地了 **四种 GE 持续策略、UE 5.8 Stacking、护盾吸收、属性委派同步移速、`URemoveOtherGameplayEffectComponent` 净化、`UImmunityGameplayEffectComponent` 免疫与 `GameplayCue` 视觉反馈**。

## 20. 下一阶段学习方向

在 **[Demo04_RPGProgression](../Demo04_RPGProgression/)** 中，我们将深入 **Base Value vs Current Value、自定义 `UGameplayEffectExecutionCalculation`（攻击/护甲/暴击伤害公式）、`UGameplayModMagnitudeCalculation`（MMC）以及击杀获取 XP → 升级驱动属性成长的完整 RPG 循环**。
