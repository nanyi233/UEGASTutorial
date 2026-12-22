# Demo07：Multiplayer Combat —— GAS 多人联机、预测与权威同步

> **UEGASTutorial（UE 5.8.4）第七课**。完整构建符合 Epic 工业标准的 **GAS 多人联机对战系统**：ASC 挂载于 `APlayerState`、Owner/Avatar 分离、`Mixed` 复制模式、`LocalPredicted` 客户端预测 vs `ServerOnly` 服务端权威执行、`DOREPLIFETIME_CONDITION_NOTIFY` 属性同步、击杀计分与重生持久化，并完成**真实双进程 Server + Client 联机验证**。

---

## 1. 项目简介

`Demo07_MultiplayerCombat` 是独立的 UE 5.8.4 C++ 多人联机工程，支持 2 名及以上玩家在 Listen Server 或 Dedicated Server 架构下进入同一竞技场 PvP 对战（先达成 3 次击杀获胜，阵亡后 2.5 秒自动重生且 PlayerState 计分与 ASC 状态不丢失）。

## 2. 完整玩法

- **场景**：带掩体柱与双阵营出生点（`PlayerStart_TeamA`、`PlayerStart_TeamB`）的多人 PvP 竞技场（`Content/Maps/Map_Demo07.umap`）。
- **技能与网络策略对照**：
  - `LMB / 1`：**Predicted Bolt（`LocalPredicted`）** — 客户端零延迟预测扣蓝与射线视觉，**仅服务器权威判定命中与扣血**，并通过 `ExecuteGameplayCue` 广播命中特效；
  - `Shift / 2`：**Predicted Dash（`LocalPredicted`）** — 预测扣除 25 耐力、挂载 `Cooldown.MP.Dash` 并突进；
  - `Q / 3`：**Server Heal（`ServerOnly`）** — 对比展示纯服务端执行策略（由服务器验证、扣蓝、回血并通过 `OnRep_Health` 复制回所有客户端）。
- **HUD 实时网络诊断**：顶部面板实时显示 `NetMode`、`Pawn Role (Authority / AutonomousProxy / SimulatedProxy)`、`ASC Owner (AMPCombatPlayerState)`、同步血蓝耐力与击杀数。

## 3. 学习目标

1. 深刻理解为什么联机玩家角色必须把 `UAbilitySystemComponent` 挂载在 **`APlayerState`** 而非 `ACharacter`（角色重生时 ASC、能力与计分不会销毁）。
2. 掌握联机双端初始化铁律：**Server 在 `PossessedBy()`**、**Client 在 `OnRep_PlayerState()`** 调用 `InitAbilityActorInfo(PlayerState, Character)`。
3. 掌握 `EGameplayEffectReplicationMode::Mixed` 与 `SetNetUpdateFrequency(100.f)` 配置。
4. 掌握 `LocalPredicted` 与 `ServerOnly` 两种 `NetExecutionPolicy` 的区别以及 **Server-Authoritative Damage（`HasAuthority(&ActivationInfo)`）** 防作弊原则。
5. 掌握 `DOREPLIFETIME_CONDITION_NOTIFY(..., REPNOTIFY_Always)` 与 `GAMEPLAYATTRIBUTE_REPNOTIFY` 保障预测回滚一致性。

## 4. 本 Demo 新增的 GAS 知识点

- `APlayerState` 挂载 ASC + `SetNetUpdateFrequency(100.f)`
- `OwnerActor (PlayerState)` vs `AvatarActor (Character)` 跨重生绑定
- `EGameplayEffectReplicationMode::Mixed`
- `PossessedBy`（Server）+ `OnRep_PlayerState`（Client）双端初始化时序
- `NetExecutionPolicy::LocalPredicted` vs `NetExecutionPolicy::ServerOnly`
- `HasAuthority(&ActivationInfo)` 服务器权威命中判定
- `AMPCombatGameState` 复制联机对局状态与 `FastReplication=True`（GameplayTags）

## 5. 前置知识

- 已完成 Demo01–06，了解 UE 基础网络概念（Server/Client、Role、Replication）。

## 6. 项目结构

```text
Demo07_MultiplayerCombat/
├── Demo07_MultiplayerCombat.uproject
├── README.md
├── Config/ (DefaultEngine / DefaultGameplayTags [FastReplication=True])
├── Scripts/GenerateAssets.py & Content/Maps/Map_Demo07.umap
└── Source/Demo07_MultiplayerCombat/
    ├── Public/
    │   ├── Core/ (Demo07GameplayTags, MPCombatPlayerState, MPCombatGameState, MPCombatGameMode)
    │   ├── Characters/MPCombatCharacter.h
    │   ├── GAS/ (MPCombatAttributeSet, Demo07Effects, Demo07Abilities)
    │   └── UI/MPCombatHUD.h
    └── Private/ (对应实现 + Tests/Demo07AutomationTests.cpp)
```

### 多人 GAS 架构图

```mermaid
flowchart TB
    subgraph Server["Server (Authority)"]
        GM["AMPCombatGameMode<br/>PostLogin / Kill / Respawn"]
        GS_S["AMPCombatGameState<br/>Replicated MatchState & Event"]
        PS_S["AMPCombatPlayerState (Owner)<br/>ASC (Mixed, 100Hz) + AttributeSet + Kills"]
        CH_S["AMPCombatCharacter (Avatar)<br/>PossessedBy -> InitAbilityActorInfo(PS, Char)"]
        PS_S <--> CH_S
    end

    subgraph Client["Client (AutonomousProxy / SimulatedProxy)"]
        GS_C["Replicated GameState"]
        PS_C["Replicated PlayerState (Owner)<br/>ASC + OnRep_Health/Mana/Stamina"]
        CH_C["AMPCombatCharacter (Avatar)<br/>OnRep_PlayerState -> InitAbilityActorInfo(PS, Char)"]
        HUD["AMPCombatHUD<br/>显示 NetMode / LocalRole / 同步数值"]
        PS_C <--> CH_C
        HUD -.-> PS_C
    end

    PS_S ==>|"Replication (Mixed) + Prediction Confirm"| PS_C
    GS_S ==>|"Actor Replication"| GS_C
    CH_C -.->|"LocalPredicted RPC"| PS_S
```

## 7. 核心类职责

| 类名 | 网络职责 |
|------|----------|
| `AMPCombatPlayerState` | 拥有复制的 ASC（`Mixed` 模式、100Hz）与 `UMPCombatAttributeSet` 及 `KillCount`/`DeathCount`，跨越 Pawn 重生持久存在 |
| `AMPCombatCharacter` | 无自有 ASC，服务端在 `PossessedBy`、客户端在 `OnRep_PlayerState` 链接到 `PlayerState` 的 ASC |
| `UGA_MPPredictedBolt` | `LocalPredicted`：客户端立即预测扣蓝和弹道显示，仅 `HasAuthority(&ActivationInfo)` 执行真实伤害和 Cue 广播 |
| `UGA_MPServerHeal` | `ServerOnly`：由服务端权威执行回血并复制同步 |
| `AMPCombatGameMode` / `AMPCombatGameState` | 服务端仲裁击杀、2.5 秒自动重生与全客户端对局状态同步 |

## 8. 重要代码解析

### 8.1 双端 ASC 初始化与跨重生绑定（`MPCombatCharacter.cpp`）

```cpp
void AMPCombatCharacter::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);
    InitAbilityActorInfoFromPlayerState();   // Server: Owner=PlayerState, Avatar=this
    ServerGrantStartupAbilitiesAndEffects(); // 仅服务端授予能力（若已授予则跨重生复用）
}

void AMPCombatCharacter::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();
    InitAbilityActorInfoFromPlayerState();   // Client: Owner=PlayerState, Avatar=this
}
```

### 8.2 客户端预测 + 服务器权威伤害（`UGA_MPPredictedBolt`）

```cpp
// 双端均可立即渲染射线反馈（零延迟手感）
DrawDebugLine(W, Start, End, HasAuthority(&ActivationInfo) ? FColor::Red : FColor::Cyan, ...);

// 只有服务器才有权判定命中与扣除目标血量！
if (HasAuthority(&ActivationInfo) && SourceChar && SourceASC && W)
{
    ...
    SourceASC->ApplyGameplayEffectSpecToTarget(*DmgSpec.Data.Get(), TargetASC);
    TargetASC->ExecuteGameplayCue(Demo07Tags::GameplayCue_MP_Impact, CueParams);
}
```

## 9. 联机预测与权威确认时序图

```mermaid
sequenceDiagram
    participant C as Client (AutonomousProxy)
    participant S as Server (Authority)
    participant T as Target Client (SimulatedProxy)

    C->>C: 按 LMB -> 生成 PredictionKey<br/>本地预测 -15 Mana + 渲染青色射线
    C->>S: ServerTryActivateAbility(PredictionKey)
    S->>S: 验证 Cost/Tags -> CommitAbility(-15 Mana)
    S->>S: HasAuthority() == true -> 权威检测命中并施加 -35 HP
    S-->>C: Confirm PredictionKey + Replicate Mana
    S-->>T: Replicate Target OnRep_Health + Multicast GameplayCue.MP.Impact
```

## 10. Gameplay Effect 复制流程

在 `EGameplayEffectReplicationMode::Mixed` 模式下：
- **Owning Client**：收到完整的 `ActiveGameplayEffects`（含冷却时间与自身 Buff），驱动本地预测与冷却 UI；
- **Simulated Proxies**：只收到聚合后的 `GameplayTags` 与 `GameplayCues`（大幅节省带宽），但仍能准确看到其他玩家身上的 `State.Dead` 与受击特效。

## 11. Attribute 同步与 `REPNOTIFY_Always`

```cpp
DOREPLIFETIME_CONDITION_NOTIFY(UMPCombatAttributeSet, Health, COND_None, REPNOTIFY_Always);
```
必须使用 **`REPNOTIFY_Always`** 而非默认的 `REPNOTIFY_OnChanged`！因为客户端本地预测修改了属性后，如果服务器拒绝并回发旧值，只有 `REPNOTIFY_Always` 才能确保 `OnRep_Health` 被触发并执行 `GAMEPLAYATTRIBUTE_REPNOTIFY` 将客户端回滚到服务器权威值。

## 12. Gameplay Tag 设计

`Config/DefaultGameplayTags.ini` 中启用 `FastReplication=True`，使高频同步的 `Cooldown.MP.*`、`State.Dead`、`GameplayCue.MP.Impact` 使用紧凑的索引表进行网络传输。

## 13. GAS 网络运行机制解析

- **Prediction Key**：GAS 预测的核心凭证，将客户端预测的 Ability 激活、Cost 扣除、Tag 变更与服务器回包关联起来，确认则保留，拒绝则原子级自动回滚。
- **Owner vs Avatar**：`PlayerState` 拥有网络所有权（NetOwner）并跨重生持久存活，`Character` 作为可随时销毁重建的物理替身（Avatar）。

## 14. 为什么采用这种架构

这是 Fortnite 与 Lyra 采用的标准 UE5 联机 GAS 架构：高响应（LocalPredicted）+ 防外挂（Server Authority 判定伤害）+ 省带宽（Mixed 复制）+ 重生零状态丢失（PlayerState ASC）。

## 15. 如果不用 GAS 会怎么实现

手写联机技能预测需要自己实现客户端预测版本号、缓冲队列、服务器对账回滚（Reconciliation）、Buff/CD 复制压缩与跨重生属性迁移，极易出现“幽灵血条”与延迟卡顿。

## 16. UE 编辑器多人运行方法

1. 用 **UE 5.8.4** 打开 `Demo07_MultiplayerCombat/Demo07_MultiplayerCombat.uproject`。
2. 点击 Play 按钮旁下拉菜单：
   - **Number of Players**: `2`
   - **Net Mode**: `Play As Listen Server`
3. 按 **Alt + P** 启动双窗口，观察：
   - 窗口 1（ListenServer / Authority）与窗口 2（Client / AutonomousProxy）各自 HUD 显示的 `NetMode`、`Pawn Role` 与 `ASC Owner`；
   - 相互使用 `LMB` 射击直至击杀，观察 2.5s 后重生且 `Kills`/`Deaths` 在 `PlayerState` 上完整保留！

## 17. 测试与验证方法

### 1) UE 5.8 Automation Test
```powershell
& "E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "e:\Dev\UEGASTutorial\Demo07_MultiplayerCombat\Demo07_MultiplayerCombat.uproject" -ExecCmds="Automation RunTests UEGASTutorial.Demo07; Quit" -unattended -nop4 -nosplash -NullRHI -TestExit="Automation Test Queue Empty"
```

### 2) 真实双进程 Listen Server + Client 联机验证
- 进程 1（Server）：`UnrealEditor-Cmd.exe Demo07_MultiplayerCombat.uproject /Game/Maps/Map_Demo07?listen -server -port=17777 -NullRHI -log`
- 进程 2（Client）：`UnrealEditor-Cmd.exe Demo07_MultiplayerCombat.uproject 127.0.0.1:17777 -game -NullRHI -log`
- 校验双端日志中的 `Server PostLogin`（Players=2）与 Client `OnRep_PlayerState` → `[ASC Init] Role=2 (AutonomousProxy) NetMode=3 (Client) HP=120 Mana=100`。

### 联机重生与状态持久化流程图

```mermaid
flowchart TD
    JOIN["Client 连接 ListenServer (127.0.0.1:17777)"] --> LOGIN["Server PostLogin + 生成 Pawn & PlayerState"]
    LOGIN --> INIT_S["Server PossessedBy -> InitAbilityActorInfo(PS, Char) + GiveAbilities"]
    LOGIN --> INIT_C["Client OnRep_PlayerState -> InitAbilityActorInfo(PS, Char)"]
    INIT_C --> COMBAT["双端 PvP 战斗 (LocalPredicted + ServerAuth Hit)"]
    COMBAT --> KILL["目标 HP == 0 -> ServerAddKill / ServerAddDeath"]
    KILL -->|"Kills < 3"| RESPAWN["2.5s 后销毁旧 Pawn 并 RestartPlayer<br/>新 Pawn 绑定同一 PlayerState & ASC!"] --> COMBAT
    KILL -->|"Kills >= 3"| OVER["GameState Replicate MatchOver + Winner"]
```

## 18. 常见问题

1. **为什么客户端进游戏后 `GetAbilitySystemComponent()` 返回 `nullptr`？**
   - 检查客户端是否在 `OnRep_PlayerState()` 中调用了 `InitAbilityActorInfo(PS, this)`，且 `AMPCombatPlayerState` 构造函数设置了 `AbilitySystemComponent->SetIsReplicated(true)`。
2. **为什么属性在客户端被预测修改后没有回滚？**
   - 检查 `GetLifetimeReplicatedProps` 中是否误用了默认的 `REPNOTIFY_OnChanged`；GAS 属性必须使用 `REPNOTIFY_Always`。

## 19. 本 Demo 学习总结

本 Demo 完整落地了生产级 UE 5.8 多人联机 GAS 架构：**PlayerState ASC、Mixed 复制、LocalPredicted vs ServerOnly、服务器权威伤害判定、跨重生状态持久化与双实例真实联机同步验证**。

## 20. 下一阶段学习方向

在最终章 **[Demo08_AdvancedGameplay](../Demo08_AdvancedGameplay/)** 中，我们将整合前 7 个 Demo 的全部核心机制，构建一个**数据驱动、模块化、三阶段 Boss 战的完整 ARPG Gameplay Framework**！
