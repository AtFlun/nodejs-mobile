# 变更日志

所有重要的项目变更都将记录在此文件中;

格式基于 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.0.0/),版本号遵循 [语义化版本](https://semver.
org/lang/zh-CN/);

---
## [26.15.0] - 2026-12-19 20:45

### 版本(version)
- 从 Node.js v26.14.0 升级到 v26.15.0（同 minor 补丁升级，非 ABI 破坏）
- NODE_MODULE_VERSION 保持 147（未变，原生模块 ABI 兼容）
- NDK 从 r27（Clang 18）升级到 r29（Clang 21.0.0）
- Python 从 3.14 升级到 3.15.2（仅跑 GYP/configure）
- Rust 从 1.75 升级到 1.100.1

### 文档(documentation)
- UPGRADE.md 升至 18.4：全文基线统一为 v26.15.0 / NDK r29 / Python 3.15.2，清理历史版本堆积
- 新增顶部 VERSION VARIABLES 块（export VER/NDKVER/PYVER），命令与路径全变量化，升级只改三行
- 附录归位、清除孤反引号、页脚新增“参考基线→验证成功后更新为基线”约定
- build.conf 对齐文档基线，删除已无用的 PYTHON_FALLBACK=3.14，注释改为“3.15 已验证成功”

### 注意事项(notes)
- **实测值非死值**：147 与 icudt 符号数 4319 均为 verify 阶段实测，升级后须以实测输出为准
- NODE_MODULE_VERSION 未变（仍 147），此前为 v26.14.0(147) 编译的原生模块仍兼容
- NDK r29 的 Clang 21 已高于 v26 建议的 19.1，可复核 UPGRADE.md 4.20.1–4.20.5 补丁是否仍需应用
- 发布物仍为 libnode.zip，结构不变（bin/<arch>/libnode.so + include/node/）

---
## [26.14.0] - 2026-12-14 20:59

### 升级
- 从 Node.js v24.19.0 升级到 v26.14.0
- NODE_MODULE_VERSION 从 137 升级到 147
- V8 从 v13.6 升级到 v14.6

### 新增
- 新增 `deps/v8/include/cppgc/atomic-ref-android.h`:NDK r27 libc++ 缺 `std::atomic_ref` 的 polyfill
  - 含 `required_alignment` 与单 `memory_order` 重载,缺一即编译失败
- `simdutf.gyp` 与 `v8.gyp` 的 `v8_base_without_compiler` 启用 `SIMDUTF_ATOMIC_REF=1` 与 `-std=gnu++20`
- 保留 `--with-intl=full-icu`(ICU 78,`icudt` 符号 4321),继续支持 `\p{...}` 与 Express 5

### 修复
- Clang 18 对 `consteval` 的缺陷:`regexp-bytecodes-inl.h` 中 5 处 `static consteval` 改 `static constexpr`
- `wasm-shuffle-reducer.cc` 的别名模板 CTAD:`ShuffleArray` 显式加 `<kSimd128Size>`
- zlib 的 `arm_neon.h` 找不到:include NDK Clang 的 `lib/clang/18/include`
- `android_getCpuFeatures` 未定义:`cpu-features.c` 加到 `zlib.gyp` 而非 `node.gyp`
- `loader.js` 适配 v26 签名(`internalOptions`),从 `NODE_PATH` 加载 `rn-bridge` JS 包装文件

### 文档
- UPGRADE.md 升至 18.2:新增 4.20 v26 专属补丁、4.3.1 升级时必须保留的文件清单

### 升级注意事项
- **原生模块需重编**:v26 的 NODE_MODULE_VERSION 为 147,此前为 v24(137)编译的原生模块不兼容
- **NDK r27 的 Clang 18 低于 v26 建议的 19.1**,已通过补丁绕过;升级 NDK 后可复核 4.20.1–4.20.5 是否仍需应用
- **Temporal 被禁用**:cargo 1.75 低于 1.86,configure 自动关闭,不影响其它功能
- 发布物仍为 `libnode.zip`,结构不变(`bin/<arch>/libnode.so` + `include/node/`)
- 剥离后体积:arm64-v8a 约 111 MB,x86_64 约 116 MB,zip 约 85.5 MB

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