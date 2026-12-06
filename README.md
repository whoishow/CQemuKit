# CQemuKit

把 QEMU 那串又长又难记的命令行参数，做成一个能在终端里按方向键操作的小界面

纯 C 加 ncursesw 写成，一个二进制就能跑，不需要图形桌面，也不依赖 Python 或 PIL（`tools/dev/` 那两个脚本只在我开发时截图用，删掉整个 `tools/` 照样编译）

仓库：<https://github.com/whoishow/CQemuKit>

## 能做什么

- 新建虚拟机，选架构、机型、CPU、核心数、内存、固件
- 磁盘和光盘都能挂，qcow2 可以现场新建、检查、扩容
- 共享文件夹，x86 客户机走 FAT 盘符，Linux 客户机走 9p
- 后台启动，进程不跟着终端走，关掉程序虚拟机还在跑
- VNC 看画面，串口控制台直接在终端里连
- 挂起和恢复，BIOS 机器写内部快照，UEFI 机器写独立内存文件
- 正常关机和强制断电，断电前一定先问一句
- 一键截图存 PNG，编码器是内置的，不调外部程序
- 看 QEMU 日志、看真实启动命令、进 QEMU 监视器敲 HMP
- 启动前自查 QEMU、固件、磁盘工具，缺什么直接给出安装命令

## 界面

### 主页

左边虚拟机列表，右边详情，`n` 新建、`s` 配置、`m` 控制、`b` 后台启动

![主页](docs/screens/home.png)

### 控制菜单

启动、暂停、挂起、关机、断电、截图、日志都在这一页，右边一栏写清楚每一项干什么

![控制菜单](docs/screens/menu.png)

### 配置页

字段名白色，没填的项用浅灰方括号标出来，右边一栏解释这个字段管什么

![配置页](docs/screens/config.png)

### 环境检查

QEMU 和固件齐不齐一眼能看到，缺的项直接给出 apt 命令，按 `y` 就修

![环境检查](docs/screens/env.png)

### QEMU 监视器

想敲 `info status`、`info block` 这种 HMP 命令，不用另外开终端

![监视器](docs/screens/monitor.png)

### 关于

版本、仓库、邮箱、作者

![关于](docs/screens/about.png)

## 依赖

界面用的是 ncurses 的宽字符版 `ncursesw`，普通版按字节算宽度，一个汉字占三字节只算两列，中文界面会错位

Debian 和 Ubuntu 装 `libncurses-dev`，Fedora 系装 `ncurses-devel`，Arch 装 `ncurses`，运行期只要 `libncursesw.so.6`

QEMU 本体按需装，x86 用 `qemu-system-x86`，ARM 用 `qemu-system-arm`，磁盘操作要 `qemu-utils`

## 编译

```sh
make            # 产出 ./cqemukit
make strict     # 五档优化加严格告警，要求 0 告警
make check      # 单元测试，不需要终端也不需要真 qemu
sudo make install   # 默认装到 /usr/local/bin，PREFIX 可改
```

Termux 里一样，装 `clang make ncurses-utils` 之后直接 `make`

## 怎么用

先 `./cqemukit` 进主页，按 `n` 建一台，填完保存，按 `b` 后台启动

常用按键：

- `↑↓` 选，`Enter` 进，`Esc` 回上一页
- `n` 新建，`s` 改配置，`m` 打开控制菜单，`x` 删掉这台
- `i` 关于页，`f` 环境检查，`q` 退出

数据默认放在 `~/cqemukit`，配置在 `conf/`，磁盘在 `disks/`，日志和 socket 跟着磁盘目录走，换机器把整个目录拷过去就能接着用

## 目录

```
cqemukit/
├── Makefile
├── README.md
├── docs/screens/         # README 用的界面截图
├── orig_vmqemu.c         # 改造前单文件备份，供 argv 回归比对
├── src/
│   ├── cqemukit.h        # 类型、宏、模块原型
│   ├── app.c             # 路径解析、首次迁移、字符串工具
│   ├── probe.c           # QEMU 与固件探测
│   ├── vm.c              # 配置、argv、生命周期、QMP
│   ├── console.c         # 串口前台控制台
│   ├── ui.c              # 所有页面
│   └── main.c            # 入口、信号、自检
├── test/test_core.c      # 纯逻辑单元测试
└── tools/                # argv 比对与开发期截图脚本
```

依赖方向是单向的：`ui → vm → app → probe`，`console → vm`，`main → 全部`

## 版本

- v1.86 源码里的注释全部清掉，代码零改动
- v1.85 危险确认改成红底白字，和错误状态条同色
- v1.84 强制断电前先确认 pid 真是 qemu，避免误杀到别的进程、整屏变黑
- v1.83 确认框直接画在当前页面底行，QMP 连不上时按进程参数里真实 socket 再连一次
- v1.82 修状态条只显示半句，日志按行读，不再切在半个汉字上
- v1.80 UEFI 虚拟机也能挂起，走 QMP 迁移写独立内存文件
- v1.75 认得出被旧进程占着的镜像，直接接管而不是报错
- v1.69 后台启动不再误报磁盘被占用
- 更早的改动看提交记录

## 联系方式

邮箱：3693257606@qq.com

有问题先看控制菜单里的 QEMU 日志，九成的启动失败都能在那行红字里找到原因
