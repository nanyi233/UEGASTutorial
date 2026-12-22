# Demo02：Ability Cost & Cooldown —— 技能资源与冷却管理

> **UEGASTutorial（UE 5.8.4）第二课**。在 Demo01 基础战斗之上，构建 **4 技能策略战斗系统**，深入掌握 **GameplayAbility 完整生命周期、Cost GE、Cooldown GE、UE 5.8 `GetDynamicSpecSourceTags` 输入路由、Tag 取消/阻塞规则与冷却 UI 查询**。

---

## 1. 项目简介

`Demo02_AbilityCostCooldown` 是一个独立的 UE 5.8.4 C++ 工程。玩家化身魔剑士（MageBlade），在竞技场面对 4 名守卫（Arena Guards），必须统筹管理 **Mana（法力）**、**Stamina（耐力）** 与各技能 **Cooldown（冷却时间）**，通过普攻回蓝、重斩清群、冲刺打断与引导治疗赢得胜利。

## 2. 完整玩法

| 按键 | 技能 | 资源消耗 | 冷却时间 | 机制亮点 |
|------|------|----------|----------|----------|
| `LMB / 1` | **Light Slash（轻斩）** | 无 | 0.35s | 快速普攻，命中每个目标回复 `+15 Mana`，取消正在引导的治疗 |
| `RMB / 2` | **Heavy Cleave（重劈）** | `30 Mana` | 4.0s | 大范围高额 AoE（2.7x 攻击力），通过 `CancelAbilitiesWithTag` 打断轻斩与治疗 |
| `Shift / 3` | **Dash（冲刺）** | `25 Stamina` | 2.5s | 向前突进，通过 `CancelAbilitiesWithTag` 强行取消一切攻击与治疗引导 |
| `Q / 4` | **Channel Heal（引导治疗）** | `25 Mana` | 6.0s | 引导 1.5s 后恢复 `+45 HP`；若被提前取消则不回血但已消耗资源与冷却 |
| `E` | **主动取消治疗** | 无 | 无 | 直接调用 `ASC->CancelAbilitiesByAbilityTag(Ability.Skill.Heal)` 演示手动 Cancel |
| `R` | **重开战斗** | - | - | 胜利或失败后重新开始 |

此外角色挂载一个 `Infinite + Periodic (0.5s)` 的 `UGE_Demo02PassiveRegen`，持续缓慢回复耐力与法力，保证技能策略循环流畅不卡死。

## 3. 学习目标

1. 掌握 `UGameplayAbility` 完整生命周期：`CanActivateAbility` → `CommitAbility`（`CheckCost` / `ApplyCost` / `CheckCooldown` / `ApplyCooldown`）→ `CancelAbility` vs `EndAbility`。
2. 掌握标准 GAS Cost GE 与 Cooldown GE 的 C++ 构建方式（UE 5.8 `UTargetTagsGameplayEffectComponent`）。
3. 掌握现代 Lyra 风格的 **InputTag 驱动技能激活**（使用 UE 5.8 `Spec.GetDynamicSpecSourceTags()`）。
4. 理解 `CancelAbilitiesWithTag` 与 `ActivationBlockedTags` 如何无硬编码实现“冲刺打断引导治疗 / 攻击中禁止重复普攻”。
5. 掌握如何用 `FGameplayEffectQuery` 查询实时冷却剩余时间并驱动技能栏 UI，无需手动维护任何 `float CooldownTimer`。

## 4. 本 Demo 新增的 GAS 知识点

- 自定义 `UAbilitySystemComponent` 子类（`UCostCooldownASC`）
- `FGameplayAbilitySpec::GetDynamicSpecSourceTags()`（UE 5.5+ 替代 `DynamicAbilityTags`）
- `CostGameplayEffectClass` 与 `CheckCost` / `ApplyCost`
- `CooldownGameplayEffectClass`（`HasDuration` GE + `Cooldown.Skill.*` Tag）与 `CheckCooldown` / `ApplyCooldown`
- `FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags` + `GetActiveEffectsTimeRemainingAndDuration`
- `CancelAbilitiesWithTag` 自动取消与 `ASC->CancelAbilities(&Tags)` 手动取消
- `EndAbility(..., bWasCancelled)` 区分正常完成与强制打断
- `Infinite + Periodic` GE 实现被动属性回复（`UGE_Demo02PassiveRegen`）

## 5. 前置知识

- 已完成 [Demo01_BasicCombat](../Demo01_BasicCombat/)，熟悉 ASC 初始化、AttributeSet、Meta Attribute 与 Instant GE。

## 6. 项目结构

```text
Demo02_AbilityCostCooldown/
├── Demo02_AbilityCostCooldown.uproject
├── README.md
├── Config/ (DefaultEngine / DefaultGame / DefaultGameplayTags / DefaultInput)
├── Scripts/GenerateAssets.py
├── Content/
│   ├── Input/ (9 个 IA_* + IMC_Demo02)
│   ├── Blueprints/ (BP_PlayerCharacter / BP_EnemyCharacter / BP_CostCooldownGameMode)
│   └── Maps/Map_Demo02.umap
└── Source/Demo02_AbilityCostCooldown/
    ├── Public/
    │   ├── Core/ (Demo02GameplayTags, CostCooldownGameMode)
    │   ├── Characters/ (Base, Player, Enemy)
    │   ├── GAS/
    │   │   ├── CostCooldownASC.h
    │   │   ├── Attributes/CostCooldownAttributeSet.h
    │   │   ├── Abilities/Demo02Abilities.h
    │   │   └── Effects/Demo02Effects.h
    │   └── UI/CostCooldownHUD.h
    └── Private/ (对应实现 + Tests/Demo02AutomationTests.cpp)
```

### 系统架构图

```mermaid
flowchart TB
    INPUT["Enhanced Input<br/>IA_LightSlash / IA_HeavyCleave / IA_Dash / IA_Heal / IA_Cancel"] -->|"AbilityInputTagPressed(InputTag)"| ASC["UCostCooldownASC<br/>DynamicSpecSourceTags 匹配 + 失败原因诊断"]
    ASC -->|"CheckCost + CheckCooldown + TagCheck"| GA1["UGA_LightSlash<br/>0 Cost / 0.35s CD / +15 Mana"]
    ASC --> GA2["UGA_HeavyCleave<br/>30 Mana / 4s CD / Cancel Light+Heal"]
    ASC --> GA3["UGA_Dash<br/>25 Stamina / 2.5s CD / Cancel All Combat"]
    ASC --> GA4["UGA_ChannelHeal<br/>25 Mana / 6s CD / 1.5s Channel"]
    GA2 --> COST["Cost GE (-30 Mana)"]
    GA2 --> CD["Cooldown GE (4s + Cooldown.Skill.HeavyCleave)"]
    COST --> AS["UCostCooldownAttributeSet<br/>Health / Mana / Stamina / AttackPower / IncomingDamage"]
    CD -->|"FGameplayEffectQuery"| HUD["ACostCooldownHUD<br/>4 槽位技能冷却条 + 拒绝原因日志"]
```

## 7. 核心类职责

| 类名 | 核心职责 |
|------|----------|
| `UCostCooldownASC` | 封装 `GiveAbilityWithInputTag`、`AbilityInputTagPressed`、`CancelAbilitiesByAbilityTag` 与 `GetCooldownRemainingByTag`，并广播激活拒绝原因 |
| `UCostCooldownAttributeSet` | 管理 `Health`、`Mana`、`Stamina`、`AttackPower` 与 Meta Attribute `IncomingDamage`，统一边界钳制 |
| `Demo02Effects` | 定义 3 个 Cost GE、4 个 Cooldown GE、属性初始化/伤害/治疗/回蓝/死亡及周期回复 GE |
| `UGA_LightSlash` / `UGA_HeavyCleave` / `UGA_Dash` / `UGA_ChannelHeal` | 4 个各具资源、冷却、Tag 互斥与取消语义的真实技能 |
| `ACostCooldownHUD` | 绘制三资源条、底部 4 槽位实时冷却进度条、拒绝/取消事件日志与敌人血条 |

## 8. 重要代码解析

### 8.1 UE 5.8 `GetDynamicSpecSourceTags()` 输入路由（`CostCooldownASC.cpp`）

```cpp
FGameplayAbilitySpec Spec(AbilityClass, Level, INDEX_NONE, GetAvatarActor());
if (InputTag.IsValid())
{
    Spec.GetDynamicSpecSourceTags().AddTag(InputTag); // UE 5.5+ 现代接口
}
return GiveAbility(Spec);
```

激活前我们利用 `CheckCooldown` 与 `CheckCost` 精准诊断拒绝原因并通知 UI：

```cpp
if (!AbilityCDO->CheckCooldown(Spec.Handle, Info))
{
    AbilityCDO->GetCooldownTimeRemainingAndDuration(Spec.Handle, Info, CooldownRem, CooldownTotal);
    OnAbilityActivationRejected.Broadcast(InputTag, FString::Printf(TEXT("On Cooldown (%.1fs left)"), CooldownRem));
    return false;
}
if (!AbilityCDO->CheckCost(Spec.Handle, Info))
{
    OnAbilityActivationRejected.Broadcast(InputTag, TEXT("Insufficient Resource (Mana/Stamina)"));
    return false;
}
```

### 8.2 Cooldown GE 与实时冷却查询

Cooldown 在 GAS 中**本质上就是一个带 `Duration` 且授予 `Cooldown.*` Tag 的普通 GameplayEffect**。HUD 查询剩余冷却无需任何 Tick 计时器：

```cpp
const FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(CooldownTag));
const TArray<TPair<float, float>> Pairs = GetActiveEffectsTimeRemainingAndDuration(Query);
```

### 8.3 `EndAbility` 区分正常完成与强制取消（`UGA_ChannelHeal`）

```cpp
void UGA_ChannelHeal::EndAbility(..., bool bWasCancelled)
{
    if (bWasCancelled && !bChannelSucceeded)
    {
        Char->PushCombatLog(TEXT("[Heal] CANCELLED before completion (0 HP restored; Cost/CD spent)"));
    }
    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
```

## 9. Ability 激活与拒绝流程

```mermaid
sequenceDiagram
    participant P as Player Input (RMB / 2)
    participant ASC as UCostCooldownASC
    participant GA as UGA_HeavyCleave
    participant AS as AttributeSet

    P->>ASC: AbilityInputTagPressed(InputTag.Skill.HeavyCleave)
    ASC->>GA: CheckCooldown() 检查 Cooldown.Skill.HeavyCleave
    alt 冷却中
        ASC-->>P: Broadcast OnAbilityActivationRejected("On Cooldown")
    else 未冷却
        ASC->>GA: CheckCost() 检查 Mana >= 30
        alt 法力不足
            ASC-->>P: Broadcast OnAbilityActivationRejected("Insufficient Resource")
        else 条件全部通过
            ASC->>GA: ActivateAbility() -> CommitAbility()
            GA->>AS: ApplyCost (Mana -= 30)
            GA->>ASC: ApplyCooldown (4.0s + Cooldown.Skill.HeavyCleave)
            GA->>ASC: CancelAbilitiesWithTag (取消 LightSlash / Heal)
            GA->>GA: 220cm AoE 挥砍并应用伤害 GE
            GA->>ASC: WaitDelay(0.4s) -> EndAbility()
        end
    end
```

## 10. Gameplay Effect 应用流程

1. **Cost GE（Instant）**：在 `CommitAbility()` 内部自动检查并应用，以负数 `Additive` 修改器扣除 `Mana` 或 `Stamina`。
2. **Cooldown GE（HasDuration）**：在 `CommitAbility()` 内部自动应用，挂载 `Cooldown.Skill.*` Tag；到期自动移除，ASC 自动恢复可释放状态。
3. **Passive Regen GE（Infinite + Periodic 0.5s）**：角色初始化时挂载，每 0.5 秒自动恢复 `+6 Stamina` 与 `+2 Mana`。

## 11. Attribute 变化流程

- 任何资源扣除或回复都会经过 `PreAttributeChange` 与 `PostGameplayEffectExecute` 钳制在 `[0, Max]` 区间；
- `CheckCost()` 内部模拟评估 Cost GE 的修改结果，确保扣除后不会低于 0（不会透支法力或耐力）。

## 12. Gameplay Tag 设计

- `Ability.Skill.*`：能力标识（用于 `CancelAbilitiesWithTag`）
- `InputTag.Skill.*`：输入绑定标签（存入 `Spec.GetDynamicSpecSourceTags()`）
- `Cooldown.Skill.*`：冷却阻塞标签（由 Cooldown GE 授予）
- `State.Attacking` / `State.Dashing` / `State.Channeling` / `State.Dead`：互斥运行时状态

## 13. GAS 运行机制解析

GAS 的冷却机制最精妙之处在于 **“冷却本身就是 GameplayEffect”**——这意味着它可以天然享受网络同步、预测回滚、冷却缩减（通过 SetByCaller/MMC 动态调整 Duration）以及与 Buff/Debuff 完全一致的查询接口。

## 14. 为什么采用这种架构

通过 `InputTag` 将 Enhanced Input 与具体 `UGameplayAbility` 解耦：角色类只需要把按键转发为 `InputTag`，热键改绑、职业换技能或装备替换技能都不必改动 `PlayerCharacter` 代码。

## 15. 如果不用 GAS 会怎么实现

传统写法需要为 4 个技能维护 4 个 `float CooldownRemaining`、4 个 `bIsCastingX` 布尔值，在 `Tick()` 中逐帧递减冷却，在 `Dash()` 里手动判断 `if (bIsHealing) { StopHealTimer(); bIsHealing = false; }`——技能一多立刻变成状态爆炸的意大利面条代码。

## 16. UE 编辑器运行方法

1. 使用 **UE 5.8.4** 打开 `Demo02_AbilityCostCooldown/Demo02_AbilityCostCooldown.uproject`。
2. 默认地图为 `/Game/Maps/Map_Demo02`，按 **Alt + P** 运行。
3. 尝试连续按 **RMB（Heavy Cleave）** 观察冷却拒绝日志；连续消耗法力至 `< 30` 观察资源不足拒绝；按 **Q（Heal）** 后立即按 **Shift（Dash）** 或 **E** 观察引导治疗被强制取消！

## 17. 测试与验证方法

```powershell
& "E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "e:\Dev\UEGASTutorial\Demo02_AbilityCostCooldown\Demo02_AbilityCostCooldown.uproject" -ExecCmds="Automation RunTests UEGASTutorial.Demo02; Quit" -unattended -nop4 -nosplash -NullRHI -TestExit="Automation Test Queue Empty"
```

自动化测试用例：
- `UEGASTutorial.Demo02.CostAndCooldown`：验证 Cost 扣除、Cooldown Tag 授予、冷却期拒绝、法力不足拒绝、LightSlash 零消耗命中回蓝。
- `UEGASTutorial.Demo02.CancelAndVictory`：验证 ChannelHeal 激活后被 Dash 通过 `CancelAbilitiesWithTag` 强制取消（0 回血），以及击杀 4 名守卫进入 Victory。

### 关键技能交互流程图

```mermaid
flowchart TD
    HEAL["按 Q 释放 ChannelHeal<br/>-25 Mana, 6s CD, 获得 State.Channeling"] --> WAIT{"1.5s 引导期间"}
    WAIT -->|"自然完成"| FINISH["OnChannelCompleted<br/>应用 UGE_Demo02Heal (+45 HP)<br/>EndAbility(bWasCancelled=false)"]
    WAIT -->|"按 E 手动取消 / 按 Shift 冲刺 / 按 RMB 重劈"| CANCEL["CancelAbility 触发<br/>自动销毁 WaitDelay Task<br/>EndAbility(bWasCancelled=true, 0 HP)"]
```

## 18. 常见问题

1. **为什么 `ChannelHeal` 被取消后法力和冷却没有退还？**
   - 因为 `CommitAbility()` 在引导开始时就调用了 `ApplyCost` 和 `ApplyCooldown`（MOBA/ARPG 常见的“起手扣费，被打断承担惩罚”设计）；若想做成完成时才扣费，只需把 `CommitAbility` 延迟到完成节点或分别调用 `CheckCost` / `CommitAbilityCooldown`。
2. **为什么不直接把 InputID 枚举硬编码给 `GiveAbility`？**
   - 传统的 `int32 InputID` 枚举难以跨模块扩展；使用 `FGameplayTag` 写入 `Spec.GetDynamicSpecSourceTags()` 是 Epic 官方 Lyra 推荐的现代模式。

## 19. 本 Demo 学习总结

本 Demo 彻底打通了 **Cost GE、Cooldown GE、Tag 互斥/取消矩阵、`GetDynamicSpecSourceTags` 输入路由与零 Tick 冷却 UI 查询**。

## 20. 下一阶段学习方向

在 **[Demo03_BuffDebuff](../Demo03_BuffDebuff/)** 中，我们将深入 GameplayEffect 的全部生命周期与高级组件：持续/无限/周期效果、叠层（Stacking）、护盾吸收、状态免疫（Immunity）、净化移除（RemoveOther）与 GameplayCue 表现系统。
