# Demo05：Combo Combat —— 动作连招、输入缓存与打断系统

> **UEGASTutorial（UE 5.8.4）第五课**。打造动作近战战斗系统，深入掌握 **自定义 `UAbilityTask`、`UAbilityTask_WaitGameplayEvent`、连招窗口（Combo Window）、输入缓存（Input Buffering）、派生分支、闪避取消（Dodge Cancel）与事件触发受击硬直打断（`FAbilityTriggerData`）**。

---

## 1. 项目简介

`Demo05_ComboCombat` 是独立的 UE 5.8.4 C++ 工程，模拟动作游戏（ARPG / 魂类 / 鬼泣风格）的近战连招与状态博弈：玩家使用 3 段轻击连招、连招窗口重击派生、无敌帧闪避取消与受击打断击败 3 名近战猛士（Bruisers）。

## 2. 完整玩法

| 按键 | 行为 | 核心机制 |
|------|------|----------|
| `LMB / 1` | **3 段轻击连招（`UGA_ComboMelee`）** | Step 1（20 伤）→ Step 2（30 伤）→ Step 3 终结技（50 伤 + 触发敌方受击硬直打断）；在前摇期间提前按下会自动写入 **Input Buffer**，窗口一开立刻无缝衔接下一段！ |
| `RMB / 2` | **重击派生终结（`UGA_HeavyBranch`）** | 仅在 `State.ComboWindow` 窗口期可激活（`ActivationRequiredTags`），取消轻击连招并打出 65 伤强打断重击 |
| `Shift / Space` | **无敌闪避取消（`UGA_DodgeCancel`）** | 通过 `CancelAbilitiesWithTag` 瞬间取消轻击后摇，获得 0.35s `State.Invulnerable` 无敌帧免疫伤害 |
| 被动触发 | **受击硬直（`UGA_HitReact`）** | 监听 `Event.Combat.HitReact` GameplayEvent 自动激活，打断目标正在进行的攻击并施加 0.6s `State.HitStun` |

## 3. 学习目标

1. 学会从零编写自定义 `UAbilityTask`（`UAbilityTask_ComboPhase`），理解 `NewAbilityTask`、`ReadyForActivation` 与 `OnDestroy` 清理机制。
2. 掌握 `UAbilityTask_WaitGameplayEvent` 结合 `SendGameplayEventToActor` 在 Ability 内部驱动状态流转。
3. 实现工业级动作游戏 **输入缓存（Input Buffering）** 与 **连招分支（Combo Branching）**。
4. 掌握 `FAbilityTriggerData`（`GameplayEvent` 自动触发受击硬直 Ability）与 `CancelAbilitiesWithTag` 打断矩阵。

## 4. 本 Demo 新增的 GAS 知识点

- 自定义 `UAbilityTask`（`UAbilityTask_ComboPhase` 模拟 Montage AnimNotifyState 时间轴，同时无缝兼容真实 Montage 通知事件）
- `UAbilityTask_WaitGameplayEvent::WaitGameplayEvent`
- `UAbilitySystemBlueprintLibrary::SendGameplayEventToActor`
- `FAbilityTriggerData`（`EGameplayAbilityTriggerSource::GameplayEvent`）
- `ActivationRequiredTags`（`State.ComboWindow` 限定重击派生时机）
- `CancelAbilitiesWithTag`（Dodge 取消攻击、HitReact 取消所有 `Ability.Combat`）
- `State.Invulnerable` 结合 AttributeSet 拦截无敌帧伤害

## 5. 前置知识

- 已完成 Demo01–04，熟悉 ASC、GE、Tag 与基础 AbilityTask（`WaitDelay`）。

## 6. 项目结构

```text
Demo05_ComboCombat/
├── Demo05_ComboCombat.uproject
├── README.md
├── Config/ & Scripts/GenerateAssets.py & Content/
└── Source/Demo05_ComboCombat/
    ├── Public/
    │   ├── Core/ (Demo05GameplayTags, ComboCombatGameMode)
    │   ├── Characters/ (ComboCharacterBase, ComboPlayerCharacter, ComboEnemyCharacter)
    │   ├── GAS/
    │   │   ├── Attributes/ComboAttributeSet.h
    │   │   ├── Effects/Demo05Effects.h
    │   │   ├── Tasks/AbilityTask_ComboPhase.h      # 自定义 AbilityTask
    │   │   └── Abilities/Demo05Abilities.h         # ComboMelee / HeavyBranch / DodgeCancel / HitReact
    │   └── UI/ComboHUD.h
    └── Private/ (对应实现 + Tests/Demo05AutomationTests.cpp)
```

### 系统架构图

```mermaid
flowchart TB
    INPUT["Player Input (LMB/RMB/Shift)"] --> ROUTER["ComboCharacterBase<br/>RequestMeleeComboInput()"]
    ROUTER -->|"未攻击"| GA_COMBO["UGA_ComboMelee (Step 1->2->3)"]
    ROUTER -->|"前摇中"| BUF["bBufferedAttack = true<br/>(输入缓存)"]
    ROUTER -->|"State.ComboWindow"| EV_ADV["SendGameplayEvent<br/>Event.Combo.Advance"]
    GA_COMBO --> TASK["自定义 UAbilityTask_ComboPhase<br/>Windup -> HitFrame -> WindowOpen -> WindowClose"]
    TASK -->|"Event.Combo.WindowOpen"| WAIT["UAbilityTask_WaitGameplayEvent"]
    BUF -.->|"窗口开启自动消费"| WAIT
    EV_ADV --> WAIT
    GA_COMBO -->|"Step 3 命中"| EV_HIT["SendGameplayEventToActor<br/>Event.Combat.HitReact"]
    EV_HIT -->|"FAbilityTriggerData"| GA_HIT["Target UGA_HitReact<br/>取消 Ability.Combat + State.HitStun"]
```

## 7. 核心类职责

| 类名 | 核心职责 |
|------|----------|
| `UAbilityTask_ComboPhase` | 自定义 `UAbilityTask`，按动作时间轴依次广播 `OnHitFrame`、`Event.Combo.WindowOpen`、`Event.Combo.WindowClose` 与 `OnSequenceFinished`，在 `OnDestroy` 中自动清理全部定时器 |
| `UGA_ComboMelee` | 管理 1→2→3 段连招状态，组合 `UAbilityTask_ComboPhase` 与 3 个并行 `WaitGameplayEvent` Task 实现输入缓存自动推进 |
| `UGA_HeavyBranch` | 要求持有 `State.ComboWindow` 才可激活，取消轻击并打出强硬直重击派生 |
| `UGA_DodgeCancel` | 取消活跃近战攻击并施加 0.35s `State.Invulnerable` 无敌帧 |
| `UGA_HitReact` | 事件驱动型被动响应能力，收到 `Event.Combat.HitReact` 自动激活并打断敌方攻击 |

## 8. 重要代码解析

### 8.1 自定义 `UAbilityTask_ComboPhase`（`AbilityTask_ComboPhase.cpp`）

```cpp
UAbilityTask_ComboPhase* UAbilityTask_ComboPhase::CreateComboPhaseTask(
    UGameplayAbility* OwningAbility, float InWindupDuration, float InWindowDuration, float InRecoveryDuration)
{
    UAbilityTask_ComboPhase* Task = NewAbilityTask<UAbilityTask_ComboPhase>(OwningAbility);
    Task->WindupDuration = FMath::Max(InWindupDuration, 0.01f);
    ...
    return Task;
}
```
关键安全守则：必须在 `OnDestroy(bool bInOwnerFinished)` 中清除全部 `FTimerHandle`，确保 Ability 被 Dodge 或 HitReact 强制取消时不会遗留悬空回调！

### 8.2 输入缓存消费（`UGA_ComboMelee::OnWindowOpenEvent`）

```cpp
ComboWindowGEHandle = ASC->ApplyGameplayEffectSpecToSelf(*ASC->MakeOutgoingSpec(UGE_ComboWindowState::StaticClass(), 1.f, Ctx).Data.Get());
if (Char && Char->HasBufferedAttack())
{
    StartComboStep(CurrentComboStep + 1); // 自动进入下一段连招！
}
```

### 8.3 `FAbilityTriggerData` 事件触发受击打断（`UGA_HitReact`）

```cpp
FAbilityTriggerData Trigger;
Trigger.TriggerTag = Demo05Tags::Event_Combat_HitReact;
Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
AbilityTriggers.Add(Trigger);
CancelAbilitiesWithTag.AddTag(Demo05Tags::Ability_Combat);
```

## 9. 连招与输入缓存时序图

```mermaid
sequenceDiagram
    participant P as Player
    participant GA as UGA_ComboMelee
    participant Task as UAbilityTask_ComboPhase
    participant Enemy as Target (Attacking)

    P->>GA: LMB -> 启动 Step 1 (Windup)
    P->>P: 前摇期提前按 LMB -> bBufferedAttack = true
    Task->>GA: OnHitFrame() -> 造成 20 伤害
    Task->>GA: Event.Combo.WindowOpen
    GA->>GA: 检测到 bBufferedAttack == true -> 立即无缝切入 Step 2!
    Task->>GA: Step 2 OnHitFrame() (30 伤) -> WindowOpen
    P->>GA: 窗口期按 LMB -> Event.Combo.Advance -> Step 3!
    Task->>GA: Step 3 Finisher OnHitFrame() (50 伤)
    GA->>Enemy: SendGameplayEvent(Event.Combat.HitReact)
    Enemy->>Enemy: 自动激活 UGA_HitReact -> 取消正在蓄力的攻击 + State.HitStun
```

## 10. Gameplay Effect 应用流程

- `UGE_ComboWindowState`（Infinite）：窗口打开时由 `UGA_ComboMelee` 应用并保存 `FActiveGameplayEffectHandle`，窗口关闭或 Ability 结束/取消时立刻精确移除；
- `UGE_InvulnerableState`（Duration 0.35s）：闪避时授予 `State.Invulnerable`，AttributeSet 在结算 `IncomingDamage` 前检查该标签直接吞掉伤害。

## 11. Attribute 变化流程

`UComboAttributeSet::PostGameplayEffectExecute` 在读取 `IncomingDamage` 后先检查 `Data.Target.HasMatchingGameplayTag(Demo05Tags::State_Invulnerable)`，实现干净利落的无敌帧免疫。

## 12. Gameplay Tag 设计

- **能力层级**：`Ability.Combat` → `.Melee` / `.HeavyBranch` / `.Dodge` / `.HitReact`（让 `HitReact` 用一个父 Tag `Ability.Combat` 即可打断全部战斗技能）
- **事件标签**：`Event.Combo.WindowOpen` / `WindowClose` / `Advance`、`Event.Combat.HitReact`
- **状态标签**：`State.Attacking` / `State.ComboWindow` / `State.Dodging` / `State.Invulnerable` / `State.HitStun` / `State.Dead`

## 13. GAS 运行机制解析

`UGameplayAbility` 天然是一个**可被外部并发打断的异步状态机**，其生命周期自动托管所有 `UAbilityTask` 的销毁。当 `UGA_DodgeCancel` 或 `UGA_HitReact` 通过 Tag 取消 `UGA_ComboMelee` 时，挂在上面的 4 个 Task（`ComboPhase` + 3 个 `WaitGameplayEvent`）全部自动调用 `OnDestroy` 安全退出！

## 14. 为什么采用这种架构

动作游戏如果直接用真实骨骼动画，只需把 `UAbilityTask_ComboPhase` 替换为 `UAbilityTask_PlayMontageAndWait`，由 AnimNotify 发送同样的 `Event.Combo.WindowOpen` / `Event.Combo.WindowClose` 即可——**`UGA_ComboMelee` 内部的连招、缓存、分支与打断代码一行都不用改！**

## 15. 如果不用 GAS 会怎么实现

手写连招状态机需要维护 `ECombatState` 枚举、多个重叠 `FTimerHandle`、在每个打断入口手动清理计时器、重置连招索引、关闭窗口标志，极易出现“闪避后连招窗口没关导致空中触发派生技”的恶性状态污染 Bug。

## 16. UE 编辑器运行方法

1. 用 **UE 5.8.4** 打开 `Demo05_ComboCombat/Demo05_ComboCombat.uproject`，按 **Alt + P** 进入 `/Game/Maps/Map_Demo05`。
2. 观察左上角绿色 **COMBO WINDOW OPEN** 提示条：
   - 连续点击 **LMB** 体验 1→2→3 段连招与提前按键输入缓存；
   - 窗口亮绿时按 **RMB** 触发重击派生终结；
   - 挥砍中途按 **Shift/Space** 触发闪避取消。

## 17. 测试与验证方法

```powershell
& "E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "e:\Dev\UEGASTutorial\Demo05_ComboCombat\Demo05_ComboCombat.uproject" -ExecCmds="Automation RunTests UEGASTutorial.Demo05; Quit" -unattended -nop4 -nosplash -NullRHI -TestExit="Automation Test Queue Empty"
```

### 动作状态流转图

```mermaid
flowchart TD
    IDLE["Idle"] -->|"LMB"| S1["Combo Step 1 (Windup)"]
    S1 -->|"HitFrame"| W1["ComboWindow Open (State.ComboWindow)"]
    S1 -.->|"前摇期提前按 LMB"| BUF["Buffered -> 自动进入 Step 2"]
    W1 -->|"LMB / Buffer"| S2["Combo Step 2"]
    W1 -->|"RMB"| HEAVY["UGA_HeavyBranch (65 伤 + 打断)"]
    S1 -->|"Shift"| DODGE["UGA_DodgeCancel (取消攻击 + 无敌帧)"]
    W1 -->|"Shift"| DODGE
    S2 -->|"HitFrame -> Window -> LMB"| S3["Combo Step 3 Finisher (50 伤 + 触发敌方 HitReact)"]
    S3 -->|"被敌方强打断"| STUN["UGA_HitReact (State.HitStun 0.6s)"]
```

## 18. 常见问题

1. **为什么 `UGA_HeavyBranch` 在平地直接按 RMB 放不出来？**
   - 因为配置了 `ActivationRequiredTags.AddTag(State.ComboWindow)`，它被设计为只能在轻击连招窗口中派生的衔接技。
2. **如何接入真实 SkeletalMesh 动画 Montage？**
   - 在 Montage 资产中添加 AnimNotify 调用 `SendGameplayEventToActor(Owner, Event.Combo.WindowOpen)`，并把 `UAbilityTask_ComboPhase` 换成 `UAbilityTask_PlayMontageAndWait` 即可零改动复用整套连招逻辑。

## 19. 本 Demo 学习总结

本 Demo 完整演练了动作游戏 GAS 实战核心：**自定义 `UAbilityTask`、`WaitGameplayEvent`、输入缓存、连招窗口与派生、无敌闪避取消与事件触发受击打断**。

## 20. 下一阶段学习方向

在 **[Demo06_ElementalCombat](../Demo06_ElementalCombat/)** 中，我们将掌握 **多目标 `TargetData`、自定义 `FGameplayEffectContext`（携带元素与反应元数据）、自定义 `UAbilitySystemGlobals` 以及火/冰/雷元素反应矩阵**。
