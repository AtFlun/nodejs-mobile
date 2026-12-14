# 变更日志

所有重要的项目变更都将记录在此文件中;

格式基于 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.0.0/),版本号遵循 [语义化版本](https://semver.
org/lang/zh-CN/);

---
## [24.19.0] - 2026-11-20 09:39

### 升级
- 从 Node.js v22.23.2 升级到 v24.19.0
- NODE_MODULE_VERSION 从 127 升级到 137
- V8 从 v12 升级到 v13.6

### 新增
- 支持 Node.js 24 的 C++20 编译要求（V8 13.6 headers 使用 `concept`/`requires`）
- 保留 `--with-intl=full-icu`，继续支持 `\p{...}` Unicode 属性转义

### 修复
- 补齐 v24 缺失的 trap-handler 桩函数（`TryHandleSignal` / `RegisterDefaultTrapHandler`），解决 host `mksnapshot` 链接失败
- 确认 `V8_TRAP_HANDLER_SUPPORTED` 在 Android 目标下强制为 false

### 升级注意事项
- **原生模块需重编**：v24 的 NODE_MODULE_VERSION 为 137，此前为 v22（127）编译的原生模块不兼容
- **原生模块开发者需启用 C++20**：在 `binding.gyp` 中加 `-std=c++20`，否则编译报 `"C++20 or later required"`
- **纯 JS 用户不受影响**：C++20 仅涉及原生代码编译，业务 JS 无需任何改动
- 发布物仍为 `libnode.zip`，结构不变（`bin/<arch>/libnode.so` + `include/node/`）

---
## [22.23.2] - 2026-09-25 02:45

### 优化
- **rn-bridge 入口解析**:CJS loader 补丁从硬编码 `rn-bridge/index.js` 改为传目录路径 `rn-bridge`,让 Node 按该目录
  `package.json` 的 `main` 字段解析

### 增强
- 支持 `rn-bridge` 入口文件名为任意后缀:`.js` / `.cjs` / `.mjs` / 未来任何扩展名
- 兼容 `type: module` 的包结构(入口可改名 `index.cjs` 而不破坏加载)

### 背景
- `@flun/nodejs-mobile-react-native` 因 `type: module` 将 rn-bridge 入口从 `index.js` 改名为 `index.cjs`
- 原先 loader 补丁按 `index.js` 定位;当入口改名后 Node 会回退到 `process._linkedBinding('rn_bridge')` 拿裸 binding(无
  `channel` 属性)
- 触发运行时崩溃:`FORTIFY: pthread_mutex_lock called on a destroyed mutex` + `Fatal signal 6 (SIGABRT)`
- 本次改动从根源解决:loader 只负责定位 rn-bridge 目录,入口文件名交给 package.json 决定