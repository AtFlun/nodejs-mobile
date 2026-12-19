# nodejs-mobile 构建与升级指南

**适用环境**:Windows 11 + WSL2 Ubuntu 24.04,项目位于 `/mnt/d/nodejs-mobile-build`
**目标平台**:Android ARM64 / x86_64,API 30(Android 11)
**编译工具链**:NDK r29 (29.0.14206865),Python 3.15.2,Rust 1.100.1,Clang 21.0.0 (NDK自带),full-icu,API30

**VERSION VARIABLES (global)**: versions in commands below use shell variables; run `export` once before any command, and on upgrade edit ONLY this block:
```bash
export VER=26.15.0          # Node.js version (= current baseline; edit on upgrade)
export NDKVER=r29           # Android NDK version
export PYVER=3.15.2         # Python version (only for GYP/configure)
```
NOTE: version numbers in history / changelog / compare tables are timestamps and stay hardcoded; commands and paths use the variables above, so an upgrade touches few lines.

---

## 一、目录结构(成功后的最终状态,含修改备注)

### 1.1 WSL 端(`/mnt/d/nodejs-mobile-build/`)

```
/mnt/d/nodejs-mobile-build/
├── android-ndk-r29/                   # NDK 安装目录(无需修改)
│   └── sources/android/cpufeatures/
│       ├── cpu-features.c             # 源文件:复制到 nodejs-mobile/deps/zlib/
│       └── cpu-features.h             # 源文件:复制到 nodejs-mobile/deps/zlib/
├── node-v18/                          # 旧版本源码(保留备用,无需修改)
├── node-v26.15.0.tar.gz               # 官方源码包
├── node-v26.15.0-headers.tar.gz       # 官方头文件包(打包 libnode.zip 用)
├── node-v26.15.0/                     # 官方源码解压目录
├── node-v26.15.0-headers/             # 官方头文件解压目录
│   └── include/node/                  # 完整的 Node.js 头文件(v22 ABI,直接打包进 libnode.zip)
├── libnode-tmp/                       # 中间暂存目录(各架构 .so,切换架构时不丢失)
│   ├── arm64-v8a/libnode.so
│   └── x86_64/libnode.so
├── nodejs-mobile/
│   ├── android-configure              # 修改:支持 Python 3.15
│   ├── android_configure.py           # 修改:添加 android_ndk_path;启用 full-icu
│   ├── android-patches/               # 保留:nodejs-mobile 特有补丁
│   ├── doc_mobile/                    # 保留:nodejs-mobile 特有文档
│   ├── node.gyp                       # 修改:添加 deps/zlib、cpu-features.c、符号导出选项
│   ├── common.gypi                    # 确认:不含 ANDROID_CPU_FEATURES
│   ├── deps/zlib/
│   │   ├── cpu_features.c             # 原 zlib 文件(保留,不修改)
│   │   ├── cpu-features.c             # 新增:从 NDK 复制
│   │   └── cpu-features.h             # 新增:从 NDK 复制
│   ├── deps/icu-tmp/
│   │   └── icudt78l.dat               # 新增:full-icu 数据文件(约 32M,configure 自动下载)
│   ├── deps/v8/src/handles/handles.h  # 修改:注释静态断言
│   ├── deps/v8/src/trap-handler/trap-handler.h          # 修改:强制 V8_TRAP_HANDLER_SUPPORTED false
│   ├── deps/v8/src/trap-handler/handler-outside.cc      # 修改:添加 TryHandleSignal 桩函数
│   ├── deps/v8/src/execution/arm64/simulator-arm64.cc   # 修改:添加 ProbeMemory 桩函数
│   ├── lib/internal/modules/cjs/loader.js               # 修改:支持 require('rn-bridge') 加载 JS 包装文件
│   ├── src/node_version.h             # 自动生成/无需手动修改
│   ├── out/Release/
│   │   ├── libnode.so                 # 编译产物(每次编译会覆盖)
│   │   └── node                       # 编译产物软链接
│   ├── out_android/                   # 最终产物目录
│   │   └── libnode.zip                # ★ 唯一发布物(完整包:bin + include,79M)
│   └── ... (其它官方源码)
├── python-build/                      # python 版本存放
└── nodejs-mobile-v24/                 # v22 及更早版本的源码与产物备份
<!-- 目录结构中node-v24.19.0相关及后续node版本略,请以实际内容为准 -->
```

### 1.2 你的测试项目端(以使用 `@flun/node-mobile-app`包为例)

```
你的项目/
├── package.json              # 你自己的
├── mobileAppConfig.js        # CLI 生成的配置(可编辑)
├── server.js                 # Node 启动脚本(你写的,或 CLI 生成的示例)
├── node_modules/             # 你的依赖
│   └── @flun/nodejs-mobile-react-native/android/
│       ├── libnode/          # ★ 唯一手动替换点(见第七、八章)
│       │   ├── bin/arm64-v8a/libnode.so
│       │   ├── bin/x86_64/libnode.so
│       │   └── include/node/           # 官方 v22 headers(含正确 ABI)
│       ├── build.gradle                # CLI 自动 patch
│       └── src/main/cpp/rn-bridge.cpp  # CLI 自动 patch
├── build/                    # 你的资源(图标、keystore 等)
│   ├── icon.png
│   └── release.keystore
│── 你的其它文件/目录...
│
└── node-mobile-app-build/    # CLI 生成的 RN 工程(可整体删除重建)
    ├── android/  ios/  App.tsx  index.js  ...
    ├── mobileApp.runtime.ts  # CLI 生成,App.tsx 读
    └── nodejs-assets/
        └── nodejs-project/   # 你的 Node 项目副本
            ├── server.js     # 你的源码
            ├── main.js       # CLI 生成,桥接代码
            ├── package.json  # 只保留 dependencies
            └── node_modules/ # 你的生产依赖
```

> **发布物唯一**:只发布 `libnode.zip`,结构与官方 nodejs-mobile 一致(`bin/<arch>/libnode.so` + `include/node/`);
  用户下载后直接替换整个插件 `android/libnode/` 目录,无需再手动改头文件;

---

## 二、环境准备(首次搭建)

### 2.1 安装 WSL2 和 Ubuntu 24.04
在 Windows 中启用 WSL2,安装 Ubuntu 24.04 LTS;

### 2.2 安装编译依赖
```bash
sudo apt update
sudo apt install -y cmake ninja-build bison flex gperf libssl-dev git wget zip
```

### 2.3 安装 Python 3.15.2
```bash
wget https://www.python.org/ftp/python/${PYVER}/Python-${PYVER}.tgz
tar -xzf Python-${PYVER}.tgz
cd Python-${PYVER}
./configure --enable-optimizations
make -j$(nproc)
sudo make altinstall
python3.15 --version
```

### 2.4 安装 Rust 1.100.1+
```bash
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
source "$HOME/.cargo/env"
rustc --version
```

### 2.5 下载 Android NDK r29
```bash
cd /mnt/d/nodejs-mobile-build
wget https://dl.google.com/android/repository/android-ndk-r${NDKVER}-linux.zip
unzip android-ndk-r${NDKVER}-linux.zip
```

### 2.6 下载官方头文件包(打包 libnode.zip 用)

```bash
VER=26.15.0   # 改成目标版本
cd /mnt/d/nodejs-mobile-build
wget https://nodejs.org/download/release/v$VER/node-v$VER-headers.tar.gz
tar -xzf node-v$VER-headers.tar.gz
mv node-v$VER node-v$VER-headers
ls -d node-v$VER-headers && ls node-v$VER-headers/include/node/ | head -5
```

> **注意**:官方源码包和头文件包解压后**目录名相同**(均为 `node-v$VER/`);必须先解压并重命名头文件包,或解压后立即 `mv`,
  否则与源码目录冲突;

---

## 三、当前基线版本

当前基线为 v$VER;下次升级从该版本出发;历史补丁的精确改动见
迁移分支(已合并),根因与判定见第四章 4.20 与第十章;

---

## 四、升级步骤(以 v$VER 为例)

> **逻辑链提醒**:本章所有修改均在**编译 `libnode.so` 之前完成**;
> **结构说明**:4.1–4.3、4.14–4.18 为通用骨架(换版本只改路径与版本号);
> 4.4–4.13 为当前版本专属补丁;升级其它大版本时以第十章的流程与检查清单为准;

### 4.0 版本升级判定索引

升级到新的大版本时,按此表逐项判断哪些补丁仍需应用;判定为"已满足"则跳过对应小节,不必逐条照做;

- **4.4 Python 版本**:configure 报 Python 不被接受时,查 `android-configure` 的 `acceptable_pythons`;
- **4.5 NDK 路径**:查 `android_configure.py` 是否已向 GYP 传递 `android_ndk_path`;
- **4.6 full-icu**:业务用到 `\p{...}` 正则时必须启用;编译后 `grep -c icudt` 非 0;
- **4.7 cpu-features**:报 `android_getCpuFeatures` 未定义时,查 `deps/zlib/` 下是否已有该源文件;
- **4.8 node.gyp**:查 android 块是否含 `V8_TRAP_HANDLER_SUPPORTED=0` 与导出选项;
- **4.9 trap-handler.h**:查 `V8_TRAP_HANDLER_SUPPORTED` 默认值是否已对 Android 关闭;
- **4.10 handles.h**:搜 `__clang_major__ >= 17` 是否仍在;该块移除则跳过;
- **4.11 CPU_FEATURES**:报 `arm_cpu_enable_pmull` 等重复符号时,查 `common.gypi` 是否加回该宏;
- **4.12 V8 源文件**:搜 `RegisterDefaultTrapHandler` 调用点;v24 必须完整执行,host 工具不受 4.8 的 `defines` 影响,见 4.19;
- **4.13 CJS loader**:搜 `Module._load` 是否仍在;`rn-bridge` 专项检查见 10.4;

### 4.1 下载并解压源码
```bash
VER=26.15.0   # 改成目标版本,与 4.2 一致
cd /mnt/d/nodejs-mobile-build
wget https://nodejs.org/dist/v$VER/node-v$VER.tar.gz
tar -xzf node-v$VER.tar.gz
```

> 若已在 2.6 节解压过头文件包并重命名为 `node-v$VER-headers/`,此处 `node-v$VER/` 是干净的源码目录;
  若解压顺序颠倒(先源码后头文件),先确认 `node-v$VER/` 里有 `node.gyp`、`deps/`、`lib/`,否则重新下载源码;

### 4.2 重命名旧项目并复制出工作目录
```bash
VER=26.15.0   # 改成目标版本
OLD=nodejs-mobile-v26-work   # 旧目录新名字,版本改这里
mv nodejs-mobile $OLD
cp -a node-v$VER nodejs-mobile
cd nodejs-mobile
```

> 必须用 `cp -a` 而不是 `mv`:保留 `node-v$VER/` 作官方对照基准,否则无法用 diff 区分项目独有文件与被改过的官方文件;
> 旧目录加 `-work` 后缀,避免与已有的 `nodejs-mobile-v24` 备份冲突;

### 4.3 复制 nodejs-mobile 特有文件
```bash
cp -r ../$OLD/android-configure .
cp -r ../$OLD/android_configure.py .
cp -r ../$OLD/android-patches .
cp -r ../$OLD/doc_mobile .
```

#### 4.3.1 升级时必须保留的文件清单

官方 tarball 不含 `.git`、仓库管理文件、本项目独有脚本与文档;v26 升级曾因此丢失 `.git` 与 22 个仓库管理文件,
`version.json` 被误删,`README.md` 等根目录 md 一度被官方版覆盖。下次升级按此执行,不得跳步;

**一、根目录所有 `.md` 文件(硬性条款:全部保留,不做内容比对)**

不管与官方 v26 是否相同、是否是 Node.js 官方文档,根目录 `.md` 一律以本项目版本为准,禁止被官方 tarball 覆盖;

```
AGENTS.md  BUILDING.md  CHANGELOG.md  CODE_OF_CONDUCT.md  CONTRIBUTING.md
GOVERNANCE.md  README.md  SECURITY.md  UPGRADE.md  glossary.md  onboarding.md
```

`AGENTS.md` 与官方内容相同但同样保留,避免后续被官方版覆盖;

**二、项目独有文件(官方 tarball 没有)**

- 构建入口:`android-configure`、`android_configure.py`、`android-patches/`、`doc_mobile/`
- 开发/发布脚本:`normalize-headers.ps1`、`gitee-release.ps1`、`release.bat`、`vcbuild.bat`、`.vscode`
- 版本文件:`version.json`(由 `gitee-release.ps1` 维护,**禁止手动修改**,否则发布脚本版本递增校验失败)
- 补丁新增文件:`deps/v8/include/cppgc/atomic-ref-android.h`、`deps/zlib/cpu-features.c`、`deps/zlib/cpu-features.h`
- `.github/workflows/build-mobile.yml`

**三、仓库管理文件(22 项,以 git 清单为准)**

`git -C nodejs-mobile ls-tree -r --name-only HEAD | grep -E "^(\.[^/]+|\.github/)" | grep -v "^\.git/"`

共 22 项:`.clang-format`、`.cpplint`、`.devcontainer/base/devcontainer.json`、`.editorconfig`、`.eslintignore`、
`.eslintrc.js`、`.gitattributes`、`.github/` 下 10 项、`.gitignore`、`.gitpod.yml`、`.mailmap`、`.nycrc`、
`.yamllint.yaml`;以及 `.git/` 整个目录;

**四、官方有但被本项目改过的编译文件(保留修改,见第四章)**

`node.gyp`、`common.gypi`、`deps/v8/src/trap-handler/trap-handler.h`、`deps/v8/src/base/atomicops.h`、
`deps/v8/include/cppgc/allocation.h`、`deps/v8/src/base/memcopy.h`、
`deps/v8/src/compiler/turboshaft/wasm-shuffle-reducer.cc`、`deps/v8/src/regexp/regexp-bytecodes-inl.h`、
`deps/zlib/zlib.gyp`、`tools/v8_gypfiles/simdutf.gyp`、`tools/v8_gypfiles/v8.gyp`、
`lib/internal/modules/cjs/loader.js`、`android-configure`、`android_configure.py`;

**五、自动识别项目独有文件(推荐,不靠记忆)**

```bash
cd /mnt/d/nodejs-mobile-build
rm -rf /tmp/off && mkdir -p /tmp/off
tar -xzf node-v<新版本>.tar.gz -C /tmp/off
git -C nodejs-mobile ls-tree -r --name-only HEAD | sort -u > /tmp/head.txt
( cd /tmp/off/node-v<新版本> && find . -type f | sed "s|^\./||" | sort -u ) > /tmp/off.txt
comm -23 /tmp/head.txt /tmp/off.txt > /tmp/own.txt
cat /tmp/own.txt   # 官方没有的全部文件,逐条确认后保留
```

**六、提取与恢复**

```bash
cd /mnt/d/nodejs-mobile-build
rm -rf _keep && mkdir -p _keep
cp -a nodejs-mobile/.git _keep/.git
# 根目录全部 .md(不管是否与官方相同)
cp -a nodejs-mobile/*.md _keep/ 2>/dev/null || true
# 项目独有脚本与文件
cp -a nodejs-mobile/android-configure nodejs-mobile/android_configure.py \
      nodejs-mobile/android-patches nodejs-mobile/doc_mobile \
      nodejs-mobile/normalize-headers.ps1 nodejs-mobile/gitee-release.ps1 \
      nodejs-mobile/release.bat nodejs-mobile/vcbuild.bat \
      nodejs-mobile/version.json _keep/ 2>/dev/null || true
# 补丁新增文件
cp -a nodejs-mobile/deps/v8/include/cppgc/atomic-ref-android.h _keep/ 2>/dev/null || true
cp -a nodejs-mobile/deps/zlib/cpu-features.c nodejs-mobile/deps/zlib/cpu-features.h _keep/ 2>/dev/null || true
# 仓库管理 22 项
git -C nodejs-mobile ls-tree -r --name-only HEAD \
  | grep -E '^(\.[^/]+|\.github/)' | grep -v '^\.git/' \
  | while read -r f; do mkdir -p "_keep/$(dirname "$f")"; cp -a "nodejs-mobile/$f" "_keep/$f"; done
```

**七、校验(任一缺失即失败,不得进入编译)**

```bash
cd /mnt/d/nodejs-mobile-build/nodejs-mobile
for f in .gitignore .gitattributes .git version.json android-configure android_configure.py \
  normalize-headers.ps1 gitee-release.ps1 release.bat vcbuild.bat \
  README.md BUILDING.md CHANGELOG.md CODE_OF_CONDUCT.md CONTRIBUTING.md GOVERNANCE.md \
  SECURITY.md UPGRADE.md glossary.md onboarding.md AGENTS.md \
  deps/v8/include/cppgc/atomic-ref-android.h deps/zlib/cpu-features.c; do
  [ -e "$f" ] || echo "缺失: $f"
done
echo "校验完成"
```

**清理时机**:校验通过且 `git status` 无 `D .xxx` 后,才可删 `_keep/`;

### 4.4 Python 版本检查

`android-configure` 的 `acceptable_pythons` 需包含当前 Python 版本;

- 当前基线:已内置 `(3, 14)`,无需改;
- 判定:`grep -n 'acceptable_pythons' android-configure`;缺当前版本时才补一行;

### 4.5 `android_ndk_path` 检查

`android_configure.py` 需向 `GYP_DEFINES` 传 `android_ndk_path`;

- 当前基线:已内置(第 33、73 行),无需改;
- 判定:`grep -n 'android_ndk_path' android_configure.py`;为空时才补;

### 4.6 修改 `android_configure.py` 启用 full-icu(Unicode 全字符支持)

#### 4.6.1 背景与问题现象

`nodejs-mobile` 的默认构建配置使用 `--with-intl=none`,不包含完整的 ICU(International Components for Unicode)数据;这会导致
V8 引擎在解析含 **Unicode 属性转义**(`\p{...}`)的正则表达式时直接抛出语法错误:

```js
const ID_START = /^[$_\p{ID_Start}]$/u;                   // SyntaxError
const ID_CONTINUE = /^[$\u200c\u200d\p{ID_Continue}]$/u;  // SyntaxError
```

典型报错信息:

```
Invalid regular expression: /^[$_\p{ID_Start}]$/u: Invalid property name in character class
```

**影响范围**:许多现代 npm 包在源码中直接使用 `\p{...}` 正则,例如:

- `path-to-regexp@8`(Express 5 的核心依赖 `router` 依赖它)
- `@flun/mailer`
- 其他大量使用 Unicode 感知校验的包

在 `--with-intl=none` 环境下,这些包一旦被 `require`/`import`,就会因为 V8 无法解析正则而失败,进而导致整个 Node.js
入口脚本(如 `server.js`)加载失败;

#### 4.6.2 修改 `android_configure.py`

将 `--with-intl=none` 改为 `--with-intl=full-icu`:

```bash
sed -i 's/--with-intl=none/--with-intl=full-icu/' android_configure.py
grep -n "with-intl" android_configure.py
```

预期输出:

```
84:    # nodejs-mobile patch: added --with-intl=full-icu and --shared
85:    os.system("./configure --dest-cpu=" + DEST_CPU
        + " --dest-os=android --openssl-no-asm --with-intl=full-icu --cross-compiling --shared")
```

#### 4.6.3 三种 ICU 配置对比

| 配置        | 含义             | 体积          | `\p{...}` 支持       |
| ----------- | ---------------- | ------------- | -------------------- |
| `none`      | 不含 ICU(原默认) | 最小          | ❌ 完全不支持         |
| `small-icu` | 仅英文区域数据   | 中等          | ⚠️ 部分支持(可能失败) |
| `full-icu`  | 完整 ICU 数据    | 最大(约 +30M) | ✅ 完全支持           |

**推荐直接使用 `full-icu`**;编译一次通常需要 30 分钟至 2 小时,使用 `small-icu` 一旦发现不够用就得重新编译,代价太高;

#### 4.6.4 验证 ICU 已启用

configure 完成后运行以下命令:

```bash
grep -i "intl\|icu" config.gypi | head -20
ls -d deps/icu* 2>/dev/null
ls -lh deps/icu-tmp/icudt*l.dat
```

预期输出应包含:

```
    "icu_small": "false",
    "icu_gyp_path": "tools/icu/icu-generic.gyp",
    "icu_path": "deps/icu-small",
    "icu_ver_major": "78",
    ...
deps/icu-small  deps/icu-tmp
-rwxrwxrwx 1 flun flun 32M ... deps/icu-tmp/icudt78l.dat
```

关键判断:

- `icu_small: false` → 表示使用的是 `full-icu`(若为 `true` 则是 `small-icu`)
- `icudt78l.dat` 存在且约 32M → 完整的 ICU 数据文件已就位

**注意**:`full-icu` 在 configure 阶段会从网络下载 ICU 数据(几百 MB 的源码包,最终生成约 32M 的 `.dat` 文件);确保 WSL
能访问外网;若下载失败,可手动下载后放入 `deps/icu-tmp/`;

### 4.7 复制 NDK CPU 特性源文件
```bash
cp ../android-ndk-r${NDKVER}/sources/android/cpufeatures/cpu-features.c deps/zlib/
cp ../android-ndk-r${NDKVER}/sources/android/cpufeatures/cpu-features.h deps/zlib/
```

### 4.8 修改 `node.gyp`
在 `'target_name': '<(node_lib_target_name)'` 部分:
- `include_dirs` 末尾添加 `'deps/zlib'`
- `sources` 列表中添加 `'deps/zlib/cpu-features.c'`
- 在 `OS=="android"` 条件块中添加:
```python
[ "OS==\"android\"", {
  "cflags": [ "-fvisibility=default" ],
  "ldflags": [ "-Wl,--export-dynamic", "-Wl,--whole-archive", "-Wl,--no-whole-archive" ],
  "defines": [ "BUILDING_V8_SHARED=1", "V8_SHARED=1", "V8_TRAP_HANDLER_SUPPORTED=0", "V8_USE_SIMULATOR=0" ],
}],
```

### 4.9 应用 `trap-handler.h` 补丁
```bash
patch -p1 < android-patches/trap-handler.h.patch
```
若失败,手动将 `deps/v8/src/trap-handler/trap-handler.h` 中 `#if V8_HOST_ARCH_X64 ... #endif` 替换为:
```c
#define V8_TRAP_HANDLER_SUPPORTED false
```

### 4.10 `handles.h` 静态断言检查

v22/v24 需注释 `__clang_major__ >= 17` 的静态断言块;

- 当前基线:上游已移除该块,无需处理;
- 判定:`grep -n '__clang_major__ >= 17' deps/v8/src/handles/handles.h`;有命中才需处理;

### 4.11 确认 `common.gypi` 不含 `ANDROID_CPU_FEATURES`
确保 `common.gypi` 的 `OS=="android"` 块中 `defines` 不包含 `ANDROID_CPU_FEATURES`;
(v20 曾需要此宏,v22 中已弃用,添加会导致 V8 编译冲突;)

### 4.12 V8 trap handler 源文件检查

v22/v24 需直接改 `handler-outside.cc` 与 `simulator-arm64.cc` 提供桩函数;

- 当前基线:两处均不需要;`!V8_TRAP_HANDLER_SUPPORTED` 分支已 `return false`,
  `simulator-arm64.cc` 的 `ProbeMemory` 调用被 `V8_TRAP_HANDLER_SUPPORTED` 条件包裹;
- 判定:仅当 host 工具链接报 `TryHandleSignal` / `RegisterDefaultTrapHandler` /
  `v8_internal_simulator_ProbeMemory` 未定义时,按 4.19 三步排查;

### 4.13 修改 Node.js CJS loader 使 `require('rn-bridge')` 可用(编译前必须完成)

#### 4.13.1 背景与原理

`rn-bridge` 在 JNI 库中通过 `NODE_MODULE_LINKED(rn_bridge, Init)` 注册为**链接绑定(Linked Binding)**;在 Node.js 18 中,
`require('rn-bridge')` 会通过全局注册表回退找到它并加载 `builtin_modules/rn-bridge/index.js`(一个 JS 包装文件,
负责把原生绑定封装成 `channel`、`app` 等用户 API);

但 Node.js 20+ 收紧了模块解析机制:
- 链接绑定不再暴露给 `require()`,只能通过 `process._linkedBinding('rn_bridge')` 访问;
- 直接 `process._linkedBinding('rn_bridge')` 返回的**仅是原生绑定对象**(只有 `sendMessage`、`registerChannel`、
  `getDataDir` 三个方法),**没有 `channel` 属性**;
- 用户业务代码(`main.js`)依赖 `rn_bridge.channel.send(...)`,此 API 由 JS 包装文件 `builtin_modules/rn-bridge/`
  目录下的入口提供(由该目录 `package.json` 的 `main` 字段决定);
- 该 JS 包装文件由 `@flun/nodejs-mobile-react-native` 的 Java 层通过
  `copyAssetFolder("builtin_modules", builtinModulesPath)` 复制到设备目录,并在启动时通过
  `setenv("NODE_PATH", modulesPath, 1)` 将该目录加入 `NODE_PATH`;

因此,正确的修复方式不是让 `require('rn-bridge')` 返回原生绑定,而是让它**加载 JS 包装文件**;

#### 4.13.2 修改 `lib/internal/modules/cjs/loader.js`

**说明**:补丁只负责定位 `rn-bridge` 目录,入口文件名交给该目录 `package.json` 的 `main` 字段解析;这样无论入口是 `.js` /
`.cjs` / `.mjs` 还是未来任何扩展名,都能正确加载,也不再受 `type: module` 改造影响;

**修改位置**:`Module._load` 函数开头(约第 1193 行)

**操作命令**:
```bash
cp lib/internal/modules/cjs/loader.js lib/internal/modules/cjs/loader.js.bak
JS='  // Nodejs-mobile: load rn-bridge JS wrapper from NODE_PATH\n'
JS+='  if (request === "rn-bridge") {\n    const path = require("path");\n'
JS+='    const fs = require("fs");\n    const nodePath = process.env.NODE_PATH || "";\n'
JS+='    const paths = nodePath.split(path.delimiter);\n'
JS+='    for (let i = 0; i < paths.length; i++) {\n      const p = paths[i];\n'
JS+='      if (p) {\n        const file = path.join(p, "rn-bridge");\n'
JS+='        if (fs.existsSync(file)) {\n'
JS+='          return Module._load(file, parent, isMain, options);\n'
JS+='        }\n      }\n    }\n  }\n'
RE='s/(Module\._load = function\(request, parent, isMain, options = kEmptyObject\) \{\n)/$1'"$JS"'/'
perl -0777 -pi -e "$RE" lib/internal/modules/cjs/loader.js
```

**验证修改**:
```bash
node --check lib/internal/modules/cjs/loader.js && sed -n '1193,1212p' lib/internal/modules/cjs/loader.js
```
预期输出包含新增的 `if (request === "rn-bridge") { ... }` 代码块,且 `node --check` 无语法错误;

**同时确保**:`rn-bridge.cpp` 中注册宏保持原样(不要改成 `NODE_MODULE_CONTEXT_AWARE`):
```cpp
NODE_MODULE_LINKED(rn_bridge, Init);
```

#### 4.13.3 JS 包装文件的位置与作用(供参考)

- **构建产物位置**(Android APK 内部 assets):
  ```
  @flun/nodejs-mobile-react-native/android/build/intermediates/assets/debug/mergeDebugAssets/builtin_modules/rn-bridge/
  ```
- **设备上的路径**(运行时由 `NODE_PATH` 指向):
  ```
  /data/data/<package>/files/nodejs-builtin_modules/rn-bridge/
  ```
- **作用**:定义 `EventChannel`、`SystemChannel`、`MessageCodec` 等类,导出 `{ app, channel }`;内部通过
  `process._linkedBinding('rn_bridge')` 获取原生绑定;

**核心代码片段**:
```js
const NativeBridge = process._linkedBinding('rn_bridge');
// ... EventChannel、SystemChannel 定义 ...
module.exports = exports = {
  app: systemChannel,
  channel: eventChannel
};
```

> **4.14–4.18 为通用步骤**:编译、剥离、打包流程与 Node 版本无关,直接复用;

### 4.14 编译 arm64-v8a(第一轮)
```bash
rm -rf out config.gypi config.mk config.status
./android-configure /mnt/d/nodejs-mobile-build/android-ndk-r${NDKVER} 30 arm64
make -j4
```

### 4.15 验证 arm64-v8a 产物
```bash
VER=26.15.0   # 改成目标版本
ls -lh out/Release/libnode.so
strings out/Release/libnode.so | grep "v$VER"
strings out/Release/libnode.so | grep NODE_MODULE_VERSION | head -1
strings out/Release/libnode.so | grep -c "icudt"    # 数值随 ICU 版本变化,非 0 即可
```

预期应显示 `v$VER`;当前基线 v$VER 下 `NODE_MODULE_VERSION` 为 147、ICU 符号数4319,147 与 4319 均为 verify 阶段实测值,非死值,升级后须以实测输出为准;

### 4.16 剥离调试符号并暂存到中间目录
```bash
cp out/Release/libnode.so out/Release/libnode.so.bak
/mnt/d/nodejs-mobile-build/android-ndk-r${NDKVER}/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip out/Release/libnode.so

# 验证剥离前后动态符号表一致
diff <(nm -D out/Release/libnode.so.bak | awk '{print $2, $3}' | sort) \
     <(nm -D out/Release/libnode.so | awk '{print $2, $3}' | sort) && \
     echo "符号表完全一致"

# 暂存到中间目录(不要放 out_android,最终只发布 libnode.zip)
mkdir -p /mnt/d/nodejs-mobile-build/libnode-tmp/arm64-v8a
cp out/Release/libnode.so /mnt/d/nodejs-mobile-build/libnode-tmp/arm64-v8a/libnode.so
ls -lh /mnt/d/nodejs-mobile-build/libnode-tmp/arm64-v8a/
```

### 4.17 编译 x86_64(第二轮)

```bash
cd /mnt/d/nodejs-mobile-build/nodejs-mobile
rm -rf out config.gypi config.mk config.status
./android-configure /mnt/d/nodejs-mobile-build/android-ndk-r${NDKVER} 30 x86_64
make -j4
```

成功后(末尾出现 `ln -fs out/Release/node node`),剥离符号并暂存:

```bash
cp out/Release/libnode.so out/Release/libnode.so.bak
/mnt/d/nodejs-mobile-build/android-ndk-r${NDKVER}/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip out/Release/libnode.so
diff <(nm -D out/Release/libnode.so.bak | awk '{print $2, $3}' | sort) \
     <(nm -D out/Release/libnode.so | awk '{print $2, $3}' | sort) && \
     echo "符号表完全一致"

mkdir -p /mnt/d/nodejs-mobile-build/libnode-tmp/x86_64
cp out/Release/libnode.so /mnt/d/nodejs-mobile-build/libnode-tmp/x86_64/libnode.so
ls -lh /mnt/d/nodejs-mobile-build/libnode-tmp/x86_64/
```

### 4.18 打包最终发布物 `libnode.zip`(唯一产物)

打包前先对 `libnode-package/libnode/include/node` 做规范化,并剔除冗余内容:

- 全部文本头文件去掉末尾换行符;
- 行宽超 123 列的行按语法折行(宏与函数声明用续行符);
- 删除 `openssl/archs/`(各架构配置副本,使用方编译用不到,占头文件条目的大半);
- 删除 `*.bak`(手工打补丁的残留);

下文的 `NODE_VER` 替换为目标版本号(如 `22.23.2`、`24.9.0`);`libnode-tmp/` 下的架构目录名以实际编译产物为准:

```bash
NODE_VER=26.15.0
cd /mnt/d/nodejs-mobile-build && rm -rf libnode-package && \
  mkdir -p libnode-package/libnode/bin/arm64-v8a libnode-package/libnode/bin/x86_64 \
  libnode-package/libnode/include && \
cp -r node-v${NODE_VER}-headers/include/node libnode-package/libnode/include/node && \
cp libnode-tmp/arm64-v8a/libnode.so libnode-package/libnode/bin/arm64-v8a/ && \
cp libnode-tmp/x86_64/libnode.so libnode-package/libnode/bin/x86_64/ && \
rm -rf libnode-package/libnode/include/node/openssl/archs && \
find libnode-package/libnode/include -name "*.bak" -delete
```

随后在 Windows 侧做头文件规范化与打包(PowerShell):

```powershell
Add-Type -AssemblyName System.IO.Compression.FileSystem
$pkg = 'D:\nodejs-mobile-build\libnode-package'
$scr = 'D:\nodejs-mobile-build\nodejs-mobile\normalize-headers.ps1'
& $scr -Root "$pkg\libnode\include\node"
$zip = Join-Path $pkg 'libnode.zip'
Remove-Item $zip -Force -ErrorAction SilentlyContinue
[IO.Compression.ZipFile]::CreateFromDirectory("$pkg\libnode", $zip,
  [IO.Compression.CompressionLevel]::Optimal, $true, [Text.Encoding]::UTF8)
Copy-Item $zip 'D:\nodejs-mobile-build\nodejs-mobile\out_android\libnode.zip' -Force
```

**不要用 `Compress-Archive`**:它把路径分隔符写成反斜杠,不是标准 zip,macOS/iOS 端可能不认;

`normalize-headers.ps1` 只处理 `include/node` 顶层与 `openssl` 第一层的头文件(`archs` 已在上一步删除);
脚本幂等,重复执行无副作用;

**最终 `out_android/` 只包含 `libnode.zip`**,结构:

```
libnode/
├── bin/
│   ├── arm64-v8a/libnode.so
│   └── x86_64/libnode.so
└── include/node/
    ├── v8-exception.h
    ├── v8-persistent-handle.h
    ├── cppgc/
    ├── libplatform/
    ├── openssl/
    └── uv/
```

验证:

```bash
cd /mnt/d/nodejs-mobile-build/nodejs-mobile/out_android && unzip -l libnode.zip | head -20
# 确认无 archs 目录、无 .bak 文件
unzip -l libnode.zip | grep -c "openssl/archs"   # 应为 0
unzip -l libnode.zip | grep -c "\\.bak$"          # 应为 0
# 确认 full-icu 数据已编入(icu 数据文件名随版本变化,先查实际名称)
unzip -p libnode.zip libnode/bin/arm64-v8a/libnode.so | strings | grep -c "icudt"
```

### 4.19 host 工具链接约束(仅当复发时处理)

**现象**:host `mksnapshot` 链接报 `TryHandleSignal` / `RegisterDefaultTrapHandler` 未定义;

**根因**:host 按 x64 Linux 编译,`trap-handler.h` 第一分支把 `V8_TRAP_HANDLER_SUPPORTED`
设为 true,而 `node.gyp` 的 `V8_TRAP_HANDLER_SUPPORTED=0` 只作用于 Android target;

**v26 状态**:`handler-outside.cc` 的 `!V8_TRAP_HANDLER_SUPPORTED` 分支已提供实现,
`EnableTrapHandler` 提前返回,不再复发;

**复发时判定**:

1. `grep -n 'V8_TRAP_HANDLER_SUPPORTED' deps/v8/src/trap-handler/trap-handler.h`;确认 x64 Linux 分支为 false;
2. `grep -n 'RegisterDefaultTrapHandler' deps/v8/src/trap-handler/handler-outside.cc`;确认调用行已替换;
3. `grep -n 'TryHandleSignal' deps/v8/src/trap-handler/handler-outside.cc`;确认桩在 namespace 内、未被 `#if` 包裹;

---

### 4.20 v26 专属补丁(实测)

v26 相对 v24 新增的源码修改;v24 已有的 4.4–4.19 在 v26 中仍需按 4.0 索引逐项判断;

#### 4.20.1 NDK r27 libc++ 缺 std::atomic_ref

**现象**:V8 14.x 多处使用 `std::atomic_ref<T>`,该 NDK 的 libc++ 未实现该符号,报
`no member named atomic_ref in namespace std`;

**根因**:部分 NDK 版本(如 r27/r28)的 libc++ 未实现 C++20 的 `std::atomic_ref`,`__cpp_lib_atomic_ref` 未定义;

**判定**:`grep -rn std::atomic_ref deps/v8/include deps/v8/src/base`;有命中且无
`deps/v8/include/cppgc/atomic-ref-android.h` 时需补;

**修复要点**(细节见 git diff):

1. 新增 `deps/v8/include/cppgc/atomic-ref-android.h`,用 clang `__atomic_*` 内置函数实现;
   须含 `required_alignment` 与单 `memory_order` 重载,缺一即编译失败;
2. `deps/v8/src/base/atomicops.h` 与 `deps/v8/include/cppgc/allocation.h` 均 include 该头文件;
3. 其它使用 `std::atomic_ref` 的文件补 `#include "src/base/atomicops.h"`;

改动涉及 deps/v8/include/cppgc deps/v8/src/base。

#### 4.20.2 simdutf 原子 Base64 API

**现象**:`simdutf::atomic_base64_to_binary_safe` / `atomic_binary_to_base64` 未声明,
`builtins-typed-array.cc` 报错;

**根因**:simdutf 的原子 API 需 `SIMDUTF_ATOMIC_REF` 宏开启;该宏只作用于 simdutf 库本身,
调用方 `v8_base_without_compiler` 看不到声明;

**修复**:`tools/v8_gypfiles/simdutf.gyp` 与 `tools/v8_gypfiles/v8.gyp` 的
`v8_base_without_compiler` 两处均需加 `defines: [SIMDUTF_ATOMIC_REF=1]`、
`cflags: [-include cppgc/atomic-ref-android.h]`、`cflags_cc: [-std=gnu++20]`、
`include_dirs: [../../deps/v8/include]`;

`-std=gnu++20` 不能用 `-std=c++20`:后者禁用 `##__VA_ARGS__` 扩展,`interface-descriptors.h` 会报错;

判定:`grep -n SIMDUTF_ATOMIC_REF tools/v8_gypfiles/*.gyp`;两文件均应有命中;

改动涉及 tools/v8_gypfiles/simdutf.gyp tools/v8_gypfiles/v8.gyp。

#### 4.20.3 Clang 18 对 consteval 的缺陷

**现象**:`deps/v8/src/regexp/regexp-bytecodes-inl.h` 中 `static consteval` 成员函数报
`cannot take address of consteval function outside of immediate invocation`;

**根因**:Clang 18 对 lambda 内 `consteval` 的处理有缺陷,Clang 19 已修复;

**判定**:`grep -n 'static consteval' deps/v8/src/regexp/regexp-bytecodes-inl.h`;
有命中即改为 `static constexpr`;两个顶层 `consteval`(`SplitNames`、`CalculateAlignedOffsets`)不动;

改动涉及 deps/v8/src/regexp/regexp-bytecodes-inl.h。

#### 4.20.4 wasm-shuffle-reducer 的 CTAD

**现象**:`wasm::SimdShuffle::ShuffleArray shuffle_bytes;` 报
`alias template requires template arguments; argument deduction only allowed for class templates`;

**根因**:`ShuffleArray` 是别名模板(`using ShuffleArray = std::array<uint8_t, N>;`),
Clang 18 不允许对别名模板做推导;

**判定**:`grep -n "ShuffleArray shuffle_bytes" deps/v8/src/compiler/turboshaft/wasm-shuffle-reducer.cc`;
有命中即需改为 `ShuffleArray<kSimd128Size>`;`kSimd128Size` 在 `v8::internal` 命名空间,
**不能加 `wasm::` 前缀**;

改动涉及 deps/v8/src/compiler/turboshaft/wasm-shuffle-reducer.cc。

#### 4.20.5 zlib 的 neon 头路径与 cpu-features.c

**现象 1**:`deps/zlib/slide_hash_simd.h` 报 `arm_neon.h: No such file or directory`;
**根因 1**:`arm_neon.h` 在 NDK Clang 的 `lib/clang/<版本>/include` 下,不在 sysroot;
**修复 1**:`deps/zlib/zlib.gyp` 的 `zlib` target 的 `include_dirs` 加该目录
(实测为 `lib/clang/18/include`,无 `64`、无小版本子目录);

**现象 2**:`android_getCpuFeatures` 未定义,链接 `openssl-cli` 时失败;
**根因 2**:`cpu-features.c` 属于 zlib 静态库,不能放在 libnode target;
**修复 2**:`deps/zlib/zlib.gyp` 的 `zlib` target 的 `sources` 加 `'cpu-features.c'`;
`node.gyp` 的 libnode target **不**加 `deps/zlib/cpu-features.c`(否则与 zlib 静态库重复定义);

改动涉及 deps/zlib/zlib.gyp。

#### 4.20.6 v26 相对 v24 的其它实测差异

| 项目                                         | v24         | v26                                                         |
| -------------------------------------------- | ----------- | ----------------------------------------------------------- |
| `NODE_MODULE_VERSION`                        | 137         | 147,原生模块必须重编                                        |
| `Module._load` 位置                          | 约 1341     | 1341,签名 `internalOptions`                                 |
| `trap-handler.h` 架构判断块                  | 需整体替换  | 仍需替换,块内多了 Loong64/RISCV64 分支                      |
| `handles.h` clang 17 断言                    | 需注释      | 上游已移除,无需处理                                         |
| `simulator-arm64.cc` 桩函数                  | 需追加      | 被 `V8_TRAP_HANDLER_SUPPORTED` 条件包裹,patch 后不需要      |
| `handler-outside.cc`                         | 需 sed 替换 | `!V8_TRAP_HANDLER_SUPPORTED` 分支已 `return false`,无需 sed |
| `android_configure.py` 的 `android_ndk_path` | 需添加      | 已内置,无需处理                                             |
| `android-configure` 的 Python 3.14           | 需添加      | 已内置 `(3, 14)`,无需处理                                   |
| `node.gyp` Android 条件块                    | 需新增      | 仍需新增,位于 libnode target 的 conditions 首项             |
| `deps/zlib` include_dirs                     | 需添加      | 仍需添加                                                    |
| `lib/internal/modules/cjs/loader.js`         | 需插入      | 仍需插入,签名 `internalOptions`                             |

#### 4.20.7 判定

按 4.0 索引逐项判断:

- 4.4 Python 3.14:`android-configure` 已内置,无需改;
- 4.5 `android_ndk_path`:`android_configure.py` 已内置,无需改;
- 4.6 full-icu:仍需应用;
- 4.7 cpu-features:仍需应用,但加到 `zlib.gyp` 而非 `node.gyp`(见 4.20.5);
- 4.8 `node.gyp`:仍需应用;
- 4.9 `trap-handler.h`:仍需应用,但 patch 内容需重写(见 4.20.1);
- 4.10 `handles.h`:上游已移除,无需应用;
- 4.11 `common.gypi`:确认不含 `ANDROID_CPU_FEATURES`,无需改;
- 4.12 V8 源文件:`simulator-arm64.cc` 桩与 `handler-outside.cc` 的 sed 均不需要(见 4.20.6);
- 4.13 `loader.js`:仍需应用,签名 `internalOptions`;
- 4.14–4.18:通用步骤,直接复用;
- 4.19 host 工具链接约束:v26 中已通过 `!V8_TRAP_HANDLER_SUPPORTED` 分支解决,无需额外修改;

v26 新增:v26 专属补丁 4.20.1–4.20.5;

---

## 五、为什么放弃 armeabi-v7a

在 x64 host 上交叉编译 32 位 arm 目标时,会依次遇到以下不可逾越的障碍:

1. **`v8config.h:914` 硬性拒绝**:
   ```
   #error Target architecture arm is only supported on arm and ia32 host
   ```
   V8 官方只允许在 arm host 或 ia32 host 上构建 arm target;即使强行 `#if 0` 绕过,后续仍会失败;

2. **Torque 工具编译失败**:Torque 是 host 工具(x64 原生),但被错误地赋予了 `V8_TARGET_ARCH_ARM` 宏,导致 8 字节对齐检查失败:
   ```
   ../deps/v8/src/objects/ordered-hash-table.tq:58:3:
   Torque Error: field value at offset [4 mod 2^4] is not 8-byte aligned.
   ```
   这是架构级不兼容,不是简单补丁能修复的;

3. **实际意义有限**:Android 从 2019 年起要求新应用提供 64 位版本,现代设备几乎全部支持 arm64-v8a;Node.js v22
   的运行时体量已远超 2015 年前的老设备能力,arm32 兼容意义不大;

**结论**:arm64-v8a + x86_64 已覆盖全部主流 Android 设备,无需 arm32;

---

## 六、构建脚本(配置驱动,build.conf + build-node.sh)

> 单一事实来源 build.conf + 单一入口 build-node.sh;arm64 与 x86_64 分开编译,一次只编一个架构,不连编。

文件(位于 nodejs-mobile-build/ 根目录,不进源码树):

- build.conf:单一事实来源(NDK 版本、API level、路径、MAKE_JOBS)
- build-node.sh:构建脚本,读 build.conf,一次只编一个 arch

build.conf 关键值(与已编成的 arm64 libnode.so 的 .note.android.ident 对齐):

    NDK_DIR=${BUILD_ROOT}/android-ndk-r${NDKVER}   # NDK 版本见第一章/2.5 与顶部 VERSION VARIABLES
    API_LEVEL=30                            # note 前4字节 1e000000 小端=30,Android 11
    MAKE_JOBS=2                             # 内存吃紧保持 2

子命令:

    ./build-node.sh list                  # 查看生效配置+路径校验(改完conf先跑)
    ./build-node.sh configure  <arch>     # 只 android-configure(几秒)
    ./build-node.sh build      <arch>     # configure+make+strip+verify+stage
    ./build-node.sh rebuild    <arch>     # 清旧配置重编
    ./build-node.sh verify     <arch>     # 只校验产物
    ./build-node.sh package               # 收集各arch so 打 libnode.zip
    ./build-node.sh clean      [arch]     # 清产物

编译(arm64 与 x86_64 分开编译,各跑各的,不连编):

    cd /mnt/d/nodejs-mobile-build
    ./build-node.sh configure x86_64      # 先验证配置
    ./build-node.sh build x86_64          # 编 x86_64
    ./build-node.sh build arm64           # 再单独编 arm64
    ./build-node.sh package               # 两个都编完再打包

产物校验:

- 架构:file out/Release/libnode.so → ELF 64-bit ... x86-64 / ARM aarch64
- 版本:llvm-readelf -x .note.android.ident out/Release/libnode.so → API30 / r29
- ICU:strings out/Release/libnode.so | grep -c icudt 应大于 0
- 日志:cfg-<arch>.log、make-<arch>.log,出错先看日志尾部

坑:裸 ./configure 报 Undefined variable android_ndk_path,必须走 android-configure
(经 GYP_DEFINES 注入 android_ndk_path / ANDROID_NDK_ROOT 并配好 LLVM toolchain)。
改版本/路径只动 build.conf 一处。发布前按 4.18 完成头文件规范化。

---
## 七、替换到 Android 项目

> 本章 `<你的项目>` 指用 `@flun/node-mobile-app` 测试的项目根目录(含 `mobileAppConfig.js` 那一层);
> - WSL 下示例:`/mnt/d/my-project`
> - Windows 下示例:`D:\my-project`

### 7.1 备份原有 libnode 目录(首次升级时必做)

```bash
cd <你的项目>/node_modules/@flun/nodejs-mobile-react-native/android
cp -r libnode libnode.bak-v18
echo "备份完成"
```

### 7.2 替换整个 libnode 目录

```bash
cd <你的项目>/node_modules/@flun/nodejs-mobile-react-native/android
rm -rf libnode
unzip -o /mnt/d/nodejs-mobile-build/nodejs-mobile/out_android/libnode.zip -d /tmp/libnode-new
mv /tmp/libnode-new/libnode ./libnode
find libnode -maxdepth 3 -type d
ls -lh libnode/bin/arm64-v8a/ libnode/bin/x86_64/
```

**整目录替换包含 `include/node/`**(官方 v22 headers),`rn-bridge.cpp` 编译时会自动用新头文件,**无需手动改 C++ 源码**;

### 7.3 声明 ABI(CLI 自动 patch)

在 `mobileAppConfig.js` 里声明你要打包的架构:

```js
android: {
  abiFilters: ['arm64-v8a', 'x86_64'],   // 只编了一个架构就只写一个
}
```

CLI 跑 `test` / `build` 时自动 patch 三处:

| 目标文件                                                                        | 内容                           |
| ------------------------------------------------------------------------------- | ------------------------------ |
| `<buildDir>/android/gradle.properties`                                          | `reactNativeArchitectures`     |
| `<buildDir>/android/app/build.gradle`                                           | `defaultConfig.ndk.abiFilters` |
| `<你的项目>/node_modules/@flun/nodejs-mobile-react-native/android/build.gradle` | `abiFilters`                   |

**无需手动操作;**

### 7.4 重编原生模块(CLI 自动)

如果 `nodejs-project` 里有原生模块(`bcrypt`、`sqlite3` 等),在 `mobileAppConfig.js` 里设:

```js
android: {
  buildNativeModules: true,
}
```

跑 `npx node-mobile-app test` 时 CLI 自动:

- 写 `<buildDir>/nodejs-assets/BUILD_NATIVE_MODULES.txt = 1`
- 设环境变量 `NODEJS_MOBILE_BUILD_NATIVE_MODULES=1`
- 重装依赖时重编原生模块

编完后**改回 `false`**(避免每次构建都重编);

**没有原生模块(纯 JS 依赖)**:跳过这步;

### 7.5 跑 CLI 完成构建

```bash
cd <你的项目>
npx node-mobile-app test
```

CLI 的指纹机制会检测 `libnode.so` / `abiFilters` 变化,**自动清 `.cxx` / `android/build` / `app/build`**,无需手动清任何缓存;

**CLI 还会自动**:
- Patch `@flun/nodejs-mobile-react-native/android/build.gradle`(Windows 平台支持、Gradle 9 `exec()` 兼容)
- Patch `<buildDir>/android/gradle.properties` 的 `reactNativeArchitectures`
- Patch 插件的 `abiFilters`

---

## 八、验证升级成功

### 8.1 检查产物

```bash
ls -lh /mnt/d/nodejs-mobile-build/nodejs-mobile/out_android/
unzip -l /mnt/d/nodejs-mobile-build/nodejs-mobile/out_android/libnode.zip | head -20
```

### 8.2 手机日志验证

```powershell
# adb 路径用环境变量,避免硬编码
$adb = "$env:LOCALAPPDATA\Android\Sdk\platform-tools\adb.exe"

# <你的 appId> 是 mobileAppConfig.js 里 appId 的值
$appId = "<你的 appId>"

& $adb logcat -c
& $adb shell am force-stop $appId
& $adb shell am start -n "$appId/.MainActivity"
Start-Sleep -Seconds 5
& $adb logcat -d | Select-String -Pattern "FATAL|AndroidRuntime|nodejs|NODEJS-MOBILE"
```

预期应看到 `Node.js v$VER`(当前基线)启动成功,无以下错误:

- `Cannot find module 'rn-bridge'`
- `TypeError: Cannot read properties of undefined (reading 'send')`
- `Invalid regular expression: /^[$_\p{ID_Start}]$/u`

### 8.3 验证 ICU(Unicode 属性转义)

**在 `server.js` 顶部临时加入**(重构后用户入口是 `server.js`,不是 `main.js`):

```js
try {
  /^[$_\p{ID_Start}]$/u;
  console.log('=== ICU check: \\p{ID_Start} OK');
} catch (e) {
  console.log('=== ICU check failed:', e.message);
}
```

抓日志:

```powershell
$adb = "$env:LOCALAPPDATA\Android\Sdk\platform-tools\adb.exe"
$appId = "<你的 appId>"

& $adb logcat -c
& $adb shell am start -n "$appId/.MainActivity"
Start-Sleep -Seconds 5
& $adb logcat -d | Select-String 'ICU check'
```

预期输出:

```
I NODEJS-MOBILE: === ICU check: \p{ID_Start} OK
```

### 8.4 环境变量补充(可选,便于自动启动)

```powershell
[Environment]::SetEnvironmentVariable(
  "Path",
  $env:Path + ";$env:LOCALAPPDATA\Android\Sdk\platform-tools",
  "User"
)
```

设置后需**重启 PowerShell** 才生效;

---

## 九、常见问题与解决方案

### 9.1 Python 版本不被接受
修改 `android-configure`,将 `(3, 14)` 添加到 `acceptable_pythons` 列表首位;

### 9.2 `android_getCpuFeatures` 未定义
复制 NDK 源文件并添加进 `libnode` 编译(见 4.7、4.8);

### 9.3 重复符号错误(如 `arm_cpu_enable_pmull`)
确保只添加 NDK 的 `cpu-features.c`,不修改 zlib 自己的编译;

### 9.4 路径错误导致 .o 文件找不到
在 `sources` 中使用相对路径;

### 9.5 `common.gypi` 语法错误
确保括号、引号、逗号正确;

### 9.6 `handles.h` 静态断言失败
注释掉相关代码块(见 4.10);

### 9.7 `trap-handler.h` 补丁应用失败
手动强制 `V8_TRAP_HANDLER_SUPPORTED false`(见 4.9);

### 9.8 编译进程被 `Terminated`
降低并行任务数,使用 `make -j2`;`nproc` 为 8、内存 7.7Gi 时,推荐 `make -j4`;

### 9.9 链接错误 `TryHandleSignal`、`RegisterDefaultTrapHandler`、`v8_internal_simulator_ProbeMemory`
直接修改 V8 源文件提供桩函数(见 4.12);

### 9.10 JNI 库链接失败(`v8::Exception::Error` 未导出)
使用 `libnode.zip` 替换整个 `libnode/` 目录(含官方 v22 头文件,无需手动改头文件);

### 9.11 运行时 `Cannot find module 'rn-bridge'`
修改 Node.js CJS loader,从 `NODE_PATH` 加载 JS 包装文件(见 4.13);

### 9.12 运行时 `TypeError: Cannot read properties of undefined (reading 'send')`
**原因**:`require('rn-bridge')` 返回的是原生绑定,而不是 JS 包装文件导出的 `{ app, channel }` 对象;
**解决**:确认 4.13 节的 `loader.js` 补丁已正确应用,并重新编译 `libnode.so`;不要将 `rn-bridge.cpp` 的注册宏改为
`NODE_MODULE_CONTEXT_AWARE`;

### 9.13 运行时 `TypeError: number 116 is not a function`(纯 ESM 加载失败)
**原因**:`path-to-regexp@8`(Express 5 的 `router` 依赖它)是纯 ESM 包,`router/lib/layer.js` 用 `require('path-to-regexp')`
加载它时,若环境中的 `require(esm)` 未生效或包缺少 `default` 导出条件,会返回非对象值;

**排查步骤**:

1. 检查 `require(esm)` 是否支持(在 `main.js` 顶部加一行 `console.log(process.features.require_module)`),预期输出 `true`;
2. 若为 `true` 但仍失败,检查报错包的 `package.json` 中 `exports` 是否有 `default` 条件;若只有 `import`,需要补上
   `"default": "./dist/index.js"`;
3. 若补上 `default` 后报 `Invalid regular expression: /^[$_\p{ID_Start}]$/u: Invalid property name`,说明 `libnode.so`
   未启用 ICU(见 4.6);

**根治方案**:启用 `--with-intl=full-icu` 重新编译 `libnode.so`(见 4.6);

### 9.14 运行时 `Invalid regular expression: /^[$_\p{ID_Start}]$/u: Invalid property name in character class`
**原因**:`libnode.so` 编译时使用了 `--with-intl=none`,V8 缺少完整 ICU 数据,无法识别 Unicode 属性转义 `\p{...}`;

**解决**:修改 `android_configure.py`,将 `--with-intl=none` 改为 `--with-intl=full-icu`,重新编译 `libnode.so`(见 4.6);

### 9.15 Windows 平台 / Gradle 9 相关构建问题

`@flun/node-mobile-app` 已内置 patch:
- Windows 平台的 `Unsupported operating system for nodejs-mobile native builds`
- Gradle 9 的 `Could not find method exec()`

跑 `npx node-mobile-app test` 时自动处理,无需手动改 `build.gradle`;

**仅当**你不用 CLI、直接跑 `react-native run-android` 时,才需要参考本仓库 `install.js` 的 `patchNodejsMobilePlugin`
逻辑手动 patch;

### 9.16 armeabi-v7a 链接失败
见第五章,放弃 arm32,只编译 arm64-v8a 和 x86_64;

### 9.17 Windows 下 `'adb' is not recognized`
环境变量 PATH 未包含 platform-tools(见 8.4);不影响应用安装,仅 `run-android` 最后自动启动失败;

### 9.18 `node-v${VER}/` 目录名冲突(源码包与 headers 包同名)
**现象**:解压 `node-v${VER}.tar.gz` 后再解压 `node-v${VER}-headers.tar.gz`,两者都解压到 `node-v${VER}/`,
后者会覆盖或污染前者;

**解决**:解压头文件包后立即改名:
```bash
tar -xzf node-v${VER}-headers.tar.gz
mv node-v${VER} node-v${VER}-headers
```
或先解压源码包并 `mv node-v${VER} nodejs-mobile`,再解压头文件包;

---

## 十、长期维护策略

### 10.1 补丁文件化

将对 Node.js 源码的所有修改固化为补丁文件,纳入版本控制:

```bash
VER=26.15.0   # 改成当前版本
cd /mnt/d/nodejs-mobile-build/nodejs-mobile
git diff > patches/nodejs-mobile-$VER-rn-bridge.patch
```

每次升级 Node.js 大版本时:

```bash
VER=26.15.0   # 改成目标版本
git apply patches/nodejs-mobile-$VER-rn-bridge.patch
```

若补丁失败,手动解决冲突后重新生成补丁;

### 10.2 需要固化的补丁列表

- `android-configure`
  - 修改内容:支持 Python 3.14;v26 已内置 `(3, 14)`,无需改
  - 修改阶段:编译前
  - 谁做:编译者
- `android_configure.py`
  - 修改内容:添加 `android_ndk_path`;v26 已内置,无需改
  - 修改阶段:编译前
  - 谁做:编译者
- `android_configure.py`
  - 修改内容:将 `--with-intl=none` 改为 `--with-intl=full-icu`
  - 修改阶段:编译前
  - 谁做:编译者
- `node.gyp`
  - 修改内容:添加 `deps/zlib`、`cpu-features.c`、符号导出选项
  - 修改阶段:编译前
  - 谁做:编译者
- `deps/v8/src/trap-handler/trap-handler.h`
  - 修改内容:强制 `V8_TRAP_HANDLER_SUPPORTED false`
  - 修改阶段:编译前
  - 谁做:编译者
- `deps/v8/src/handles/handles.h`
  - 修改内容:注释静态断言
  - 修改阶段:编译前
  - 谁做:编译者
- `deps/v8/src/trap-handler/handler-outside.cc`
  - 修改内容:禁用 trap handler 桩函数;v24 必须完整执行,缺一即 host 链接失败(见 4.19)
  - 修改阶段:编译前
  - 谁做:编译者
- `deps/v8/src/execution/arm64/simulator-arm64.cc`
  - 修改内容:模拟器桩函数(仅 arm64)
  - 修改阶段:编译前
  - 谁做:编译者
- `lib/internal/modules/cjs/loader.js`
  - 修改内容:从 `NODE_PATH` 加载 `rn-bridge` JS 包装文件
  - 修改阶段:编译前
  - 谁做:编译者
- `rn-bridge.cpp`
  - 修改内容:**无需修改**--原版代码在 v22 头文件下直接编译通过(`NODE_MODULE_LINKED` 注册宏保持原样)
  - 修改阶段:-
  - 谁做:无需处理
- `build.gradle`
  - 修改内容:Windows 支持、Gradle 9.0、ABI 限制
  - 修改阶段:替换 libnode 后
  - 谁做:**CLI 自动**(`install.js`)
- `deps/v8/include/cppgc/atomic-ref-android.h`
  - 修改内容:**新增文件**;`std::atomic_ref` 的 clang `__atomic_*` polyfill,含 `required_alignment` 与单 `memory_order` 重载
  - 修改阶段:编译前
  - 谁做:编译者
- `deps/v8/include/cppgc/allocation.h`
  - 修改内容:include `cppgc/atomic-ref-android.h`
  - 修改阶段:编译前
  - 谁做:编译者
- `deps/v8/src/base/atomicops.h`
  - 修改内容:include `cppgc/atomic-ref-android.h`;`memcopy.h` 等 6 个文件补 `#include "src/base/atomicops.h"`
  - 修改阶段:编译前
  - 谁做:编译者
- `tools/v8_gypfiles/simdutf.gyp`
  - 修改内容:`SIMDUTF_ATOMIC_REF=1`、`-std=gnu++20`、`-include cppgc/atomic-ref-android.h`、include `deps/v8/include`
  - 修改阶段:编译前
  - 谁做:编译者
- `tools/v8_gypfiles/v8.gyp`
  - 修改内容:同上四项,加在 `v8_base_without_compiler` target
  - 修改阶段:编译前
  - 谁做:编译者
- `deps/v8/src/regexp/regexp-bytecodes-inl.h`
  - 修改内容:5 处 `static consteval` 改 `static constexpr`(Clang 18 缺陷);保留两个顶层 `consteval`
  - 修改阶段:编译前
  - 谁做:编译者
- `deps/v8/src/compiler/turboshaft/wasm-shuffle-reducer.cc`
  - 修改内容:`ShuffleArray` 显式模板参数 `ShuffleArray<kSimd128Size>`(不带 `wasm::` 前缀)
  - 修改阶段:编译前
  - 谁做:编译者
- `deps/zlib/zlib.gyp`
  - 修改内容:`zlib` target 的 `sources` 加 `cpu-features.c`;`include_dirs` 加 NDK Clang 的 include 目录(含 `arm_neon.h`)
  - 修改阶段:编译前
  - 谁做:编译者

> 采用整目录替换(`libnode.zip`)时,**不再需要对插件头文件(`v8-exception.h`、`v8-persistent-handle.h`)做补丁**,因为官方 v22
  headers 本身就是正确的 ABI;

### 10.3 每次升级 Node.js 大版本的标准流程

**起步:升级前先确认三件事**

1. 新版本的 `BUILDING.md` 要求的最低 Python 与编译器版本;与 4.4、4.5 对照;
2. 新版本 V8 的 trap handler 默认策略;与 4.9、4.12 对照;
3. `lib/internal/modules/cjs/loader.js` 中 `Module._load` 是否仍存在;与 4.13、10.4 对照;

确认后按以下顺序执行:

1. 下载新版本源码并重命名旧项目;
2. 下载官方 headers 包,解压后改名为 `<version>-headers/`(避免与源码目录同名);
3. 复制 nodejs-mobile 特有文件;
4. **按 4.0 判定索引逐条判断 4.4–4.13 哪些补丁仍需应用**,只应用判定为"需要"的;
5. 检查补丁是否全部成功;如失败,手动解决并重新生成补丁;
6. 编译 arm64 → 剥离 → 暂存到 `libnode-tmp/arm64-v8a/`;
7. 编译 x86_64 → 剥离 → 暂存到 `libnode-tmp/x86_64/`;
8. 按 4.18 打包 `out_android/libnode.zip`(含剔除冗余与头文件规范化);
9. 替换到 Android 项目(整个 `libnode/` 目录),应用 Android 侧补丁(`build.gradle`);
10. 重新编译 Android 项目;
11. 验证运行;

### 10.4 每次升级 Node.js 大版本时对 `rn-bridge` 相关的重点检查清单

升级到 Node.js 24+ 或更高版本时,**必须逐项确认**:

1. **`lib/internal/modules/cjs/loader.js`** 中 `Module._load` 函数是否仍存在于相近位置?
   - 若 Node.js 官方重构了 CJS loader,需重新定位 `Module._load` 并插入补丁;
   - 若 Node.js 官方已支持链接绑定被 `require()` 解析,可移除本补丁;

2. **`@flun/nodejs-mobile-react-native` 的 `builtin_modules/rn-bridge/` 目录** 是否仍通过
   `process._linkedBinding('rn_bridge')` 获取原生绑定?

3. **`NODE_PATH` 机制**是否仍由 `native-lib.cpp` 的 `setenv("NODE_PATH", ...)` 设置?

4. **`rn-bridge.cpp` 的注册宏**是否仍为 `NODE_MODULE_LINKED`?

5. **Node.js 官方 `process._linkedBinding`** 是否仍存在?

6. **`--with-intl=full-icu`** 在新版本 Node.js 中是否仍是有效选项?

7. **官方 headers 包**是否需要重新适配?
   - 检查 `node-vXX/include/node/v8-exception.h` 中 `Error` / `TypeError` 是否为双参数;
   - 检查 `v8-persistent-handle.h` 中 `GlobalizeReference` 是否为值传递;
   - 若官方头文件已符合新版本 ABI,则直接可用;

8. **测试运行**:应用启动后,`main.js` 中 `require('rn-bridge')` 应返回包含 `channel` 和 `app` 属性的对象;

9. **host 工具链接**:v24 的 `mksnapshot` 按 x64 Linux 编译,`V8_TRAP_HANDLER_SUPPORTED` 不受 `node.gyp` 控制;见 4.19;

10. **v24 原生模块**:`NODE_MODULE_VERSION` 为 137;带 C++ 代码的包需以 `-std=c++20` 重编,纯 JS 项目不受影响;

11. **部分 NDK 版本 libc++ 缺 `std::atomic_ref`**:V8 14.x 多处使用;确认 `deps/v8/include/cppgc/atomic-ref-android.h`
    存在且含 `required_alignment` 与单 `memory_order` 重载;见 4.20.1;

12. **simdutf 原子 Base64 API**:确认 `simdutf.gyp` 与 `v8.gyp` 的 `v8_base_without_compiler` 均含
    `SIMDUTF_ATOMIC_REF=1`、`-std=gnu++20`、`-include cppgc/atomic-ref-android.h`;见 4.20.2;

13. **Clang 18 的 `consteval` 缺陷**:`regexp-bytecodes-inl.h` 中 `static consteval` 成员函数需改
    `static constexpr`;保留两个顶层 `consteval`;见 4.20.3;

14. **别名模板 CTAD**:`wasm-shuffle-reducer.cc` 中 `ShuffleArray` 需显式模板参数,
    `kSimd128Size` 不带 `wasm::` 前缀;见 4.20.4;

15. **zlib 的 neon 路径**:该 NDK 的 `arm_neon.h` 在 `lib/clang/<版本>/include` 下(无 `64`、无小版本子目录),
    需加到 `zlib.gyp` 的 `include_dirs`;`cpu-features.c` 也加在 `zlib.gyp` 而非 `node.gyp`;见 4.20.5;

16. **v26 原生模块**:`NODE_MODULE_VERSION` 为 147;带 C++ 代码的包需重编,编译标准与 v24 相同(`-std=c++20`);

### 10.5 长期优化方向

**当前方案**:发布完整 `libnode.zip`,用户下载后直接替换整个 `libnode/` 目录;
- 优点:与官方 nodejs-mobile 结构一致;官方 v22 头文件已包含 ABI 适配;业务代码零侵入;
- 缺点:依赖 Node.js 内部 CJS loader 的实现细节(`loader.js` 补丁);

**长期演进**:将 `rn_bridge` 注册为 Node.js 官方内置模块(使用 `NODE_MODULE_CONTEXT_AWARE_INTERNAL` + 内置模块列表),
彻底摆脱对 `loader.js` 的修改;

---

## 十一、总结

本指南基于实际升级过程编写,当前基线 v$VER;下次升级从该版本出发;关键点:

1. 保留 nodejs-mobile 特有文件;
2. 修改构建配置以支持 Python 3.14;
3. 解决 `android_getCpuFeatures` 链接问题;
4. 确认 `common.gypi` 不含 `ANDROID_CPU_FEATURES`;
5. 精确修改 `node.gyp` 和 `common.gypi`;
6. v22 中额外处理 V8 静态断言、trap handler 和模拟器;
7. 注意编译资源限制,使用 `make -j4` 或 `make -j2`;
8. **启用 `--with-intl=full-icu`**;
9. 编译前修改 `loader.js`,从 `NODE_PATH` 加载 `rn-bridge` JS 包装文件;
10. 替换 `libnode/` 目录(无需改 `rn-bridge.cpp`);
11. 修改 `build.gradle`,解决 Windows 平台、Gradle 9.0、ABI 限制问题;
12. 多架构支持:arm64-v8a + x86_64;armeabi-v7a 放弃;
13. **唯一发布物**:`out_android/libnode.zip`,含 `bin/<arch>/libnode.so` + `include/node/`(官方 v22 headers);
14. 用户下载后直接替换插件 `android/libnode/` 整个目录,无需再手动改头文件;
15. **官方源码包与 headers 包解压后目录同名**,必须先解压 headers 并改名(`node-v${VER}-headers/`),避免与源码目录冲突;
16. 将补丁固化,每次升级重新应用,并按 10.4 节清单逐项检查;
17. v24 的 host 工具链接约束(4.19)是相对 v22 唯一新增的源码修改;其余补丁相同;
18. v26 新增:部分 NDK 版本 libc++ 缺 `std::atomic_ref`(4.20.1)、simdutf 原子 Base64 API(4.20.2)、
    Clang 18 的 `consteval` 缺陷(4.20.3)、别名模板 CTAD(4.20.4)、zlib 的 neon 路径(4.20.5);

---

## 附录、构建机制(单一事实源)

本目录用「单一事实源」机制维护 libnode.so 的 Android 交叉编译:改版本只改
一个文件,脚本自动跟随,杜绝"编完发现和文档/配置不一致"。

### A.1 三个文件的分工

- `build.conf`:★唯一事实源,所有版本号/路径都在这里,其它文件都从它派生;
- `build-node.sh`:构建脚本,source build.conf 后按子命令执行,不硬编码任何版本;
- 本文档(UPGRADE.md):升级指南 = 当前配置 + 历史根因(遇到某类报错怎么判)。

### A.2 build.conf 变量顺序约定(踩过的坑)

派生变量(值里含 ${XXX})必须写在被引用变量**之后**,否则 source 时被引用
变量尚未定义,会展开成空。例如 HEADERS 依赖 NODE_VER,顺序必须是:

    NODE_VER=26.15.0                                    # 先定义
    HEADERS=${BUILD_ROOT}/node-v${NODE_VER}-headers/...  # 后派生

若顺序颠倒,HEADERS 会展开成 `node-v-headers`(中间空)。

### A.3 日常命令

    ./build-node.sh build arm64      # configure+make+strip+verify+stage(单架构)
    ./build-node.sh build x86_64
    ./build-node.sh package          # 汇总两架构 .so + include 打成 libnode.zip
    # 其它:configure <arch> / rebuild <arch> / clean [arch] / verify <arch>

产物:out_android/libnode.zip → libnode/bin/{arm64-v8a,x86_64}/libnode.so + include/node/

### A.4 升级四步(理想情况只改 build.conf)

1. 改 build.conf:NODE_VER(必改)、NDK_DIR(换 NDK 时)、PYTHON(Python 升级时,
   需先冒烟测 GYP 兼容);派生路径(HEADERS 等)自动跟随 NODE_VER;
2. 同步本文档"当前配置"行(版本/NDK/Python/Rust/体积);历史根因章节保留原意
   (它们是方法,不绑死具体版本);
3. 下载对应 node-v${NODE_VER}.tar.gz 与 -headers.tar.gz,按 4.18 重做头文件规范化;
4. 构建 + 核对:

       ./build-node.sh build arm64 && ./build-node.sh build x86_64 && ./build-node.sh package

   verify 阶段打印 ABI / NDK 标识 / icudt 符号数 / 版本串,人工核对一眼。

**文档版本**:18.4(4.3.1 重写保留清单含根目录 md 硬性条款;2.6/4.1/4.2/4.3/4.15/8.2 通用化,引入 VER/OLD 变量;本文件为参考基线文件：编译前以它为准，编译并测试验证成功后须将新版本更新为基线版本)
**最后更新**:2026-12-19
**作者**:根据实际升级过程整理