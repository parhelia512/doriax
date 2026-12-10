# Python / Ruby 脚本支持实施状态

更新时间：2026-12-06

## 当前范围

目标是在现有 Lua 脚本支持基础上加入：

- Python：使用 pocketpy。
- Ruby：使用 mruby。
- Python 和 Ruby 需要覆盖与 Lua 等价的引擎脚本 API，包括生命周期、属性、事件、EntityReference、对象、数学、ECS、IO、动作、线程、网络和平台服务。
- 编辑器、场景序列化、动态 bundle、导出、编辑器插件和运行时需要识别 `.py` 与 `.rb`。
- pocketpy 和 mruby 按 Lua 的仓库内源码、静态 CMake 目标方式接入。

此前曾暂停代码实现；随后已完成 native 运行时目标的静态归档。没有新增或运行测试，也没有提交代码。

## 已确认的仓库和依赖状态

### Doriax 主仓库

- 路径：`E:\doriax\doriax`。
- 分支：`main`。
- 暂存区和提交未发生变化；当前存在未提交的脚本类型和资源识别修改，详见“已完成部分”。
- 最近基线提交：`9de485be UI polygons with every point below zero on an axis keep their size and full texture (#154)`。
- 主构建使用 CMake 3.20+，第三方库主要通过仓库内 `add_subdirectory` 接入。
- 主工程没有自己的 `enable_testing()` 或 `add_test()`；现有 CI 主要配置、编译、安装和打包，不执行 Doriax 脚本行为测试。

### pocketpy

- 原始路径：`E:\doriax\pocketpy`。
- Git 提交：`2318ef5854fb061964d2b923fa76397636f03d6e fix https://github.com/pocketpy/pocketpy/issues/580`。
- 工作树此前为 clean。
- 已将运行所需的 `include`、`src` 和 `CMakeOptions.txt` 复制到主仓库：`engine/libs/pocketpy`。
- 主仓库内当前约有 170 个已复制文件；源码树没有提交预构建 `.a`、`.lib`、`.dll`、`.so`、`.dylib` 或对象文件。native 构建目录已生成 `build-script-native/libs/pocketpy/libpocketpy.a`，大小约 2.5 MiB。
- 原仓库的 CMake 使用 `src/*.c` 构建静态或共享 `pocketpy`，C11，线程开启时链接 `Threads::Threads`，Windows 链接 `ws2_32`，Unix 在 OS/DLL 开启时链接 `dl`。
- 公开 C API 已确认可用：VM 初始化/销毁、VM context、回调、源码执行、模块/导入、值和容器构造、属性访问、调用、类型创建和 `py_bind*` 注册函数。
- pocketpy 原仓库的 `3rd/periphery` 子模块未初始化；基础 VM 不需要该可选模块。

### mruby

- 原始路径：`E:\doriax\mruby`。
- Git 提交：`4a173a8a10b8f695fa1367d0a441c2cc15ab013c mruby-task-thread: format the README table as prettier does`。
- 已将 `include`、`src` 和 `mrbgems` 复制到主仓库：`engine/libs/mruby`。
- 主仓库内当前约有 683 个已复制文件。
- mruby 公开头文件存在，包括 `mruby.h`、`mrbconf.h`、`mruby/compile.h`、`mruby/error.h`、`mruby/data.h` 等。
- 可用运行时 API 已确认包括 `mrb_open`、`mrb_close`、`mrb_load_nstring`、`mrb_protect`、`mrb_define_class`、`mrb_define_method`、`mrb_define_class_method`、数据对象和 GC 相关 API。
- mruby 使用 Ruby/Rake 构建系统，不提供可直接复用的官方 CMakeLists。
- mruby 的 `mruby-compiler` 依赖 Prism 子模块和构建期生成文件；已在原始 mruby 仓库初始化 Prism 子模块，但主仓库复制目录需要同步该内容。
- 已生成并纳入源码树的 `include/mruby/presym/id.h`、`include/mruby/presym/table.h`、`amalgam/mruby.c` 和 `amalgam/mruby.h`，并加入 `engine/libs/mruby/CMakeLists.txt`。native 构建目录已生成 `build-script-native/libs/mruby/libmruby.a`，大小约 3.0 MiB。
- 不能使用系统 MRI Ruby 代替 mruby。

## 已完成的调查

### Lua 运行时入口

现有 Lua 生命周期集中在 `engine/core/script/LuaBinding.cpp`：

1. `LuaBinding::createLuaState()` 创建 `lua_State`，注册绑定、项目 loader 和辅助函数。
2. `LuaBinding::init()` 从 `lua://main.lua` 或 `lua://lua/main.lua` 执行全局入口，受 `NO_LUA_INIT` 控制。
3. `initializeLuaScripts(Scene*)` 分三阶段：加载模块并创建实例、解析 EntityReference、调用 `init()`。
4. 实例通过 Lua registry reference 保存；事件 tag 按实例地址生成。
5. `cleanupLuaScripts` 按 tag 删除 Engine/Scene/网络/服务/物理订阅，释放 registry ref，清空脚本状态。
6. `LuaBinding::cleanup()` 在 Engine 关闭时释放 Lua VM。

主要调用边界：

- `Engine::systemInit()` 创建 Lua state。
- `Engine::systemShutdown()` 先清理可能持有回调的服务和网络，再关闭 Lua VM。
- `BundleManager` 默认将 Lua 初始化和单实体清理作为脚本回调；支持替换回调。
- `Generator.cpp` 生成 `initScripts`、`cleanupEntityScripts`、`cleanupScripts`。
- 编辑器 `Conector.cpp` 通过动态库符号调用生成的脚本入口。
- `Scene::prepareScripts()` 和生成代码保证场景脚本初始化前场景状态稳定。
- `EntityRegistry::destroyEntity()` 本身不会自动清理脚本；清理依赖生成代码、BundleManager、编辑器连接和场景切换路径。

### Lua 绑定范围

Lua 注册入口按以下八个领域文件组织，并由 `LuaBinding::registerClasses` 按固定顺序调用：

1. `CoreClassesLua.cpp`：Engine、Scene、Bundle、事件订阅、资源、EntityRegistry、输入、系统、广告、内购、WebPortal、Network 和 RPC/sync 辅助。
2. `ObjectClassesLua.cpp`：Object 及对象派生类、EntityHandle、渲染和物理对象。
3. `ActionClassesLua.cpp`：Action、TimedAction、各种动作、粒子动作、Animation、Ease 和轨道动作。
4. `ECSClassesLua.cpp`：子系统、EntityManager、动作/UI/粒子/音频/tilemap/渲染/地形/水/物理组件。
5. `IOClassesLua.cpp`：IO 相关类型。
6. `MathClassesLua.cpp`：Vector2/3/4、Rect、Sphere、矩阵、Quaternion、Plane、AABB、OBB、Ray。
7. `UtilClassesLua.cpp`：Angle、Base64、Color。
8. `ThreadClassesLua.cpp`：ResourceBuildInfo、OverallBuildProgress、ResourceProgress、ThreadPoolManager。

迁移时只能复用这些文件的领域清单、继承关系、属性语义、枚举分组和条件编译边界，不能复用 LuaBridge 的 `userdata`、metatable、registry、stack 或 closure 实现。

### 构建和资源链路

- `engine/libs/lua/CMakeLists.txt` 显式列出 Lua C 源文件并创建静态 `lua` 目标。
- `engine/CMakeLists.txt` 在 `libs/lua` 加入子目录，在 `DORIAX_SRCS` 中编译 LuaBinding 和八个 Lua 绑定文件，并把 `lua` 作为 `doriax` 的 PUBLIC 链接依赖。
- Windows、Linux、macOS、iOS、Android、Emscripten 的 Lua 资源路径和宏各不相同。
- Emscripten 通过 preload 进入虚拟文件系统；Android 通过 Gradle assets；macOS/iOS 复制到 bundle；Windows/Linux 使用输出目录和 `DORIAX_LUA_PATH`。
- Xcode 工程与 CMake 的 Lua 源文件和宏存在漂移：Xcode Lua 源 phase 包含命令行 `lua.c`/`luac.c`，CMake 静态库不包含它们；macOS Xcode 目标未明确设置 `LUA_USE_MACOSX`。

## 已完成的代码部分

以下修改已存在于工作区，尚未提交：

### 脚本类型和序列化

- `engine/core/component/ScriptComponent.h`
  - 增加 `ScriptType::PYTHON` 和 `ScriptType::RUBY`。
  - 增加 `isLuaScriptType`、`isCppScriptType`、`isEmbeddedScriptType` 辅助函数。
  - 更新脚本路径和实例字段注释，仍暂时保留旧的 `void* instance` 和 Lua `ScriptProperty::luaRef` 兼容表示。

- `editor/Stream.cpp`
  - YAML 类型字符串增加 `python` 和 `ruby`。
  - 读取时兼容 `py`、`rb`、旧的 `script_lua`、`subclass` 和 `script_class`。

- `editor/Factory.cpp`
  - 生成代码类型字符串增加 `ScriptType::PYTHON` 和 `ScriptType::RUBY`。

- `editor/util/Util.h`
  - 脚本扩展名列表增加 `.py` 和 `.rb`。
  - 增加 Python/Ruby 文件判定函数。

这些修改只覆盖了数据模型和基础文件识别，尚未覆盖编辑器所有 Lua 专用分支。

### 依赖源码

- `engine/libs/pocketpy` 已复制 pocketpy 的公共头和 C 源码，并通过 `CMakeLists.txt` 创建静态 `pocketpy` target。
- `engine/libs/mruby` 已复制 mruby 的头、核心 C 源和 mrbgems，并通过生成的 amalgam 源码、presym 头文件和 `CMakeLists.txt` 创建静态 `mruby` target。
- `engine/CMakeLists.txt` 已按 Lua 的源码内置方式加入两个 target、include 路径和运行时源文件；共享 Native binding 源始终编译以支持 Lua proxy，Xcode 也已登记运行时、代理、Native binding 源文件及第三方静态归档脚本。

## CMake 静态目标接入现状

native 配置已经完成 pocketpy、mruby 和 doriax 静态目标的构建：

- `build-script-native/libs/pocketpy/libpocketpy.a` 已生成，大小约 2.5 MiB。
- `build-script-native/libs/mruby/libmruby.a` 已生成，大小约 3.0 MiB。
- `build-script-native/libdoriax.a` 已生成，大小约 968 MiB；最终归档命令成功完成，最近一次归档时间为 2026-12-06 20:41。
- Lua-only 配置也已成功生成 `build-script-off/libdoriax.a`。
- 当前结果只证明 native 静态归档阶段成功，不代表 Python/Ruby 脚本行为、编辑器完整目标或所有平台构建已经验证。
- 运行时入口已经由 `ScriptRuntime` 接入 Engine、Scene、BundleManager、Generator 和编辑器 play/rollback 路径；编辑器属性解析、创建/附加、代码编辑、资源窗口、AI 操作、CLI、导出和生成代码已加入 Python/Ruby 分支，但仍需行为级验证。
- `Scene` 的实体/组件移除和析构路径现在统一经过 BundleManager 的脚本 stopper，因此直接销毁带 C++ 脚本的实体也会执行生成 cleanup；`Project` 析构、项目重置和 play 收尾会清理静态 BundleManager 回调及 Lua 路径解析器。
- 根 CMake 的 API 生成命令现在声明 Lua、Python、Ruby 三个 stub 输出，并依赖新增 Native binding 源/头文件；重新配置和 `generate_api_suggestions` 目标构建成功。Android、Emscripten 和 Apple 的脚本资源仍统一走导出的 `lua` 资源树，尚未进行这些平台的完整编译。
- 导出资源链已静态核对：`copyLua`、`copyAssets`、ResourcePack、Android assets、Emscripten preload、Apple/CMake bundle 和桌面 loose files 对 `.py/.rb` 使用一致的 `lua/` 映射；自定义 Lua 根、项目根和 assets 根重合场景均有去重逻辑，未发现确定性遗漏或重复复制。

## 后续实施计划

### 阶段 1：固定依赖和第三方目标

1. 同步 `engine/libs/pocketpy` 的完整源码和 CMake 配置，创建静态 `pocketpy` target。
2. 为 mruby 固定提交、初始化 Prism 子模块，并确定生成 `presym`、Prism 文件和 `mrblib` 的方式。
3. 创建 `engine/libs/mruby/CMakeLists.txt`。目标应只包含嵌入式 mruby，不包含 `mruby`、`mirb`、`mrbc` 命令行入口；生成物必须进入构建目录，不能修改源码树。
4. 为 Windows MSVC/MinGW、Linux/macOS/iOS、Android 和 Emscripten 分别声明线程、系统库、C/C++ ABI 和平台宏。
5. 在 `engine/CMakeLists.txt` 和根 `CMakeLists.txt` 接入 include、子目录、目标链接和编辑器 API 生成依赖；同步 Xcode 工程和 Android Gradle 资源/目标设置。

### 阶段 2：统一运行时和句柄

1. 扩展 `ScriptProperty`，为非 Lua 脚本保存运行时中立句柄和 VM generation；运行态句柄不写入 YAML。
2. 新增 `ScriptRuntime.*`，统一 create/init/start/stop/cleanup/module-cache/error 协议。
3. 保留 `LuaBinding` 行为，通过适配器接入统一协调层；不要破坏 Lua registry、LuaDebugger、Logic Graph 或 `NO_LUA_INIT`。
4. 新增 `PythonBinding.*` 和 `RubyBinding.*`，实现 VM 创建/销毁、资源加载、脚本模块/类解析、实例创建、属性注入、EntityReference、`init()`、事件 tag 清理和 generation 检查。
5. 将 Engine、BundleManager、Generator 生成代码和 Conector 的脚本入口改为统一协调层，并覆盖 rollback、release、场景停止和编辑器预览路径。

### 阶段 3：引擎 API 绑定

1. 以八个 Lua 绑定文件作为领域清单。
2. 先实现共同值转换和对象所有权规则，再为 pocketpy 和 mruby 分别注册类、方法、属性、枚举和静态函数。
3. 重点处理 Vector/Color/Quaternion、EntityHandle、Object 派生类、ECS 组件、物理条件宏、Action 回调、Network RPC/sync、ThreadPoolManager 单例和服务回调。
4. Python 使用 `py_bind*`、`py_newtype`、`py_get/setattr`、`py_call`、import callback 和异常格式化。
5. Ruby 使用 `mrb_define_*`、`mrb_data_type`、`mrb_funcall`、`mrb_protect` 和 GC root；不能把 `mrb_value` 当永久裸指针保存。

### 阶段 4：编辑器和导出

1. 完成 `ProjectUtils` 的 Python/Ruby 属性读取和统一 `ScriptProperty` 转换。
2. 修改 `Project` 的路径重映射、删除清理、脚本目录和热重载逻辑，同时保留 `luaDir` 配置兼容。
3. 修改 `ScriptCreateDialog`、`Properties`、`CodeEditor`、`ResourcesWindow`，增加 Python/Ruby 模板、过滤器、路径验证和编辑器入口。
4. 修改 AI Executor/Registry、CLI、Factory 和 Generator，支持 `python`/`ruby`、`.py`/`.rb`，并防止新脚本被当成 C++ 源文件。
5. 修改 Exporter、ResourcePack 和各平台资源复制/打包，将 Python/Ruby 源码放入稳定的脚本资源树。
6. 更新 API suggestions/IDE overlay，使新语言的公开 API 文档和编辑器识别一致。

### 阶段 5：用户明确要求验证实现后

当前不新增或运行测试。用户明确要求验证时，再执行：

1. Lua-only 配置和构建回归。
2. pocketpy/mruby 静态目标和编辑器/standalone 构建。
3. 无窗口脚本 smoke/集成测试：源码执行、错误 traceback、属性、EntityReference、事件清理、动态 bundle、VM 重建。
4. 编辑器创建/附加/保存/重新打开混合 Lua/Python/Ruby/C++ 场景。
5. 桌面导出运行和资源 pack 加载。
6. 按条件覆盖 Android、Apple 和 Emscripten 构建路径。

## 关键依赖和风险

### 依赖

- pocketpy 固定提交 `2318ef5854fb061964d2b923fa76397636f03d6e`。
- mruby 固定提交 `4a173a8a10b8f695fa1367d0a441c2cc15ab013c`，并保留其 Prism 子模块版本。
- mruby 构建当前依赖 Rake/Ruby 生成 presym、Prism 和 mrblib 文件；需要决定是将生成流程接入 CMake，还是提供固定生成物。
- Windows MSVC/MinGW 不能混用不同运行库构建的 pocketpy/mruby 静态库。
- 目标平台的线程、`dl`、`ws2_32`、Android、Apple 和 Emscripten 资源/链接设置必须绑定到具体 target。

### 风险

- 绑定 API 规模很大；LuaBridge 语法和 Lua userdata 不能直接迁移，必须为 pocketpy 和 mruby 重写对象包装、重载分派、回调和 GC 管理。
- 现有 `ScriptEntry::instance` 同时表示 C++ 指针和 Lua registry ref；在统一句柄完成前，混合脚本清理和跨语言 EntityReference 容易产生错误。
- `EntityRegistry::destroyEntity()` 不负责脚本清理；任何遗漏的生成代码、BundleManager、编辑器连接或场景切换路径都会留下事件订阅或 VM root。
- mruby 当前源码不是一个可直接用 CMake 编译的完整生成树；缺少 presym/Prism/mrblib 生成物时，静态目标无法可靠配置。
- Xcode 与 CMake 是并行工程，新增源文件和静态依赖若只改一套，Apple 构建会漂移。
- Python/Ruby 属性解析如果直接执行项目脚本，可能触发副作用；编辑器应使用受限加载约定或明确的属性声明协议。
- 资源导出必须确保 `.py`/`.rb` 不进入 C++ glob，也要保证 loose files、ResourcePack、Emscripten preload、Android assets 和 Apple bundle 使用同一资源布局。

## 当前暂停点

native 静态归档、Xcode 代理源登记和直接实体销毁时的 C++ 脚本清理已完成。当前工作仍未提交，也没有运行测试；下一步应在用户明确要求验证时，检查 Python/Ruby 行为、编辑器完整目标、Apple/Android/Emscripten 构建以及混合脚本生命周期，而不能把当前归档成功视为完整功能完成。
