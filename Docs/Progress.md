# 项目进度日志（Progress）

- **当前阶段**：M7（`Demo07_MultiplayerCombat`）已完成并验收 → 进入 M8（`Demo08_AdvancedGameplay`）构建验证
- **目标引擎版本**：Unreal Engine 5.8.4（`E:\UE_5.8`）
- **已完成 Demo**：7 / 8（`Demo01` ~ `Demo07`）
- **当前正在开发的 Demo**：`Demo08_AdvancedGameplay`

## 已完成的里程碑与 GAS 知识点

| 里程碑 | 状态 | 覆盖的核心 GAS 知识点 |
|--------|------|------------------------|
| M0 基础规划与 UE 5.8 API 核验 | 已完成 | 核验 UE 5.8 `BuildSettingsVersion.V7`、`Unreal5_8`、`SetAssetTags`、`GetDynamicSpecSourceTags`、`SetStackingType` 与 `UGameplayEffectComponent` 体系 |
| Demo01_BasicCombat | **已完成（编译+资产+测试全通过）** | ASC、IAbilitySystemInterface、AttributeSet、`IncomingDamage` Meta Attribute、Instant/Infinite GE、SetByCaller、UE 5.8 `UTargetTagsGameplayEffectComponent`、基础 GA、死亡阻断、HUD |
| Demo02_AbilityCostCooldown | **已完成（编译+资产+测试全通过）** | GA 生命周期、Cost GE、Cooldown GE、`GetDynamicSpecSourceTags` InputTag 路由、`FGameplayEffectQuery` 冷却查询、`CancelAbilitiesWithTag` 取消、`EndAbility(bWasCancelled)` |
| Demo03_BuffDebuff | **已完成（编译+资产+测试全通过）** | Instant/Duration/Infinite/Periodic GE、Stacking (上限5/刷新/衰减)、Shield 优先吸收、`URemoveOtherGameplayEffectComponent`、`UImmunityGameplayEffectComponent`、`UGameplayCueNotify_Static` |
| Demo04_RPGProgression | **已完成（编译+资产+测试全通过）** | Base vs Current Value、`UExecCalc_RPGDamage`（护甲减伤/暴击/等级缩放）、`UMMC_LevelScaledMaxHealth`、`IncomingXP` 升级成长循环 |
| Demo05_ComboCombat | **已完成（编译+资产+测试全通过）** | 自定义 `UAbilityTask_ComboPhase`、`WaitGameplayEvent`、连招窗口、输入缓存、重击派生、无敌闪避取消与 `FAbilityTriggerData` 事件受击打断 |
| Demo06_ElementalCombat | **已完成（编译+资产+测试全通过）** | `FGameplayAbilityTargetData_ActorArray`、自定义 `FElementalGameplayEffectContext`、`UAbilitySystemGlobals` (`DefaultGame.ini`)、Melt/Overload/Superconduct 元素反应矩阵 |
| Demo07_MultiplayerCombat | **已完成（编译+资产+测试+双进程真实联机全通过）** | PlayerState ASC、`Mixed` 复制、`LocalPredicted` vs `ServerOnly`、服务器权威伤害、双进程真实 ListenServer+Client UDP 同步 |
| Demo08_AdvancedGameplay | 进行中（编译与验证中） | 数据驱动技能配置（`UAbilitySetDataAsset` / `UBossPhaseDataAsset`）、模块化 GAS 架构、3 阶段 Boss 战完整框架 |

## 已解决的问题
1. **仓库历史保护**：识别到远端仓库根目录已包含 UE 5.3 `MyProject3` 与 403.5MB 资产；采用保留既有目录不动 + 新建 8 个轻量化独立 UE 5.8 工程的方案，避免覆盖且避免 Git 仓库体积膨胀。
2. **UE 5.8 现代 API 适配**：直接检查 `E:\UE_5.8` 引擎源码头文件，提前规避 UE 5.5–5.7 弃用的 `AbilityTags`、`DynamicAbilityTags`、`StackingType` 直接字段访问问题。

## 未解决的问题
- 暂无。

## 下一步执行计划
1. 提交 M0 基础规划文档 Commit。
2. 完整开发 `Demo01_BasicCombat`（工程配置、C++ GAS 核心、战斗玩法、HUD、Asset 生成脚本、AutomationTest），依次执行编译、资产生成、运行测试、编写 20 节教学文档并提交 Commit。
3. 持续推进 Demo02 → Demo08，每完成一个 Demo 均执行全套验证与独立 Commit。
