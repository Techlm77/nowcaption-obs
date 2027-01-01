[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# 适用于 OBS 的 NowCaption

为您的直播和视频提供实时字幕，由 NowCaption 自己的语音模型在您自己的电脑上生成。把 NowCaption 添加到 OBS Studio 中的麦克风、桌面音频、游戏或任何其他音频源上，说出的话就会以字幕形式出现在您的直播中：无论是 Twitch、YouTube、Kick、Facebook、Instagram，还是您直播或上传视频的任何其他平台。这些字幕，以及保存在录像旁边的字幕文件，都可以在您自己的频道上自由使用。

适用于 OBS 的 NowCaption 支持 Windows、macOS 和 Linux，需要 OBS Studio 31 或更高版本。

## 功能

- **从任何音频源生成字幕。** NowCaption 滤镜监听一个音频源：您的麦克风、嘉宾的通话、桌面音频、游戏、媒体源中的视频。声音永远不会离开您的电脑。
- **屏幕字幕，样式由您决定。** 在场景中添加一个 *NowCaption 字幕* 源并设置样式：任何已安装的字体、字号和字重，文字颜色（白、黄、青柠绿、青色等，或您自定义的颜色），描边，柔和的阴影，背景框（颜色、不透明度、内边距、圆角，或不要背景框，或贴合文字），对齐、宽度、行数、行距、全部大写，随说话逐渐淡入的文字，向上滑动的行，以及停止说话后字幕保留多久。每个字幕源都有自己的外观，所以每个场景都可以有自己的样式。在您没有直播或录制时，它会显示示例文字，方便您实时调整样式。
- **或写入文本源。** 已经有一个按您喜欢的样式设置好的“文本 (GDI+)”或“文本 (FreeType 2)”源？滤镜可以改为把字幕写入其中（请为它选择包含该语言文字的字体：中文需要在那里使用中文字体，而 NowCaption 字幕源会自己找到合适的字体）。波斯语及其他从右往左书写的语言，请使用 NowCaption 字幕源：OBS 的文本源会收到为其准备好的文本，但 NowCaption 字幕源的显示效果最好。
- **字幕随直播流发送。** 它还可以把字幕直接放进直播流里发送，适用于让观众在播放器中开启字幕（CC）的平台。
- **字幕文件。** 每段录像旁边都会生成一个 `.srt` 字幕文件，可以直接和视频一起上传。
- **词语更正与脏话过滤。** 更正语音模型听错的名称和词语，例如 obstudio → OBS Studio，或设定一个词的写法，例如 OBS；如有需要，还可以遮盖、隐藏或删除脏话。
- **30 种语言。** 英语，以及阿拉伯语（العربية）、保加利亚语（Български）、中文（普通话）、克罗地亚语（Hrvatski）、捷克语（Čeština）、丹麦语（Dansk）、荷兰语（Nederlands）、芬兰语（Suomi）、法语（Français）、德语（Deutsch）、希腊语（Ελληνικά）、希伯来语（עברית）、印地语（हिन्दी）、匈牙利语（Magyar）、印度尼西亚语（Bahasa Indonesia）、意大利语（Italiano）、日语（日本語）、立陶宛语（Lietuvių）、波斯语（فارسی）、波兰语（Polski）、葡萄牙语（Português）、罗马尼亚语（Română）、俄语（Русский）、斯洛伐克语（Slovenčina）、西班牙语（Español）、瑞典语（Svenska）、土耳其语（Türkçe）、乌克兰语（Українська）和越南语（Tiếng Việt）。每种语言在您选择时下载一次（约 120 MB；中文 166 MB），之后保存在您的电脑上。
- **对电脑负担很轻。** 语音模型只占用一个 CPU 线程，与您的游戏和编码器同时运行；字幕不使用显卡。

即将推出：字幕的实时**翻译**。所有语言完成后，NowCaption 将在字幕出现时把它们实时翻译成另一种语言。

## 隐私

- **您的声音留在您的电脑上。** 语音在您自己的电脑上离线识别。音频绝不会被上传、被插件录制或发送到任何地方。
- **只为您的观众能听到的声音生成字幕：** 源被静音、音量调到零、没有按住“按住讲话”键、源已关闭，或源不在您的直播或录像中时，都不会生成任何字幕。
- **无需账户，没有跟踪。** 无需登录，没有分析统计，没有遥测，没有崩溃报告，不检查更新。
- **只在您点击时联网。** 只有当您点击 **下载**（英语或其他语言）或 **检查新语言** 时，插件才会联网。语言来自 NowCaption 自己在 GitHub 和 Hugging Face 上发布的版本，通过 HTTPS 传输，每个文件在使用前都会用其 SHA-256 校验。它唯一发送的是自己的名称和版本（例如 `NowCaption-OBS/0.1.0`），和任何下载一样。
- **字幕只去您让它去的地方：** 您的场景、您选择的文本源、您自己录像旁边的 `.srt` 文件，以及（如果您开启）随直播流一起传到您直播平台的流内字幕。
- 语言下载完成后，完全不需要联网即可使用。

## 使用方法

1. 在 OBS 的混音器中右键点击您的麦克风（或任何音频源），选择 **滤镜**，点击 **+**，然后选择 **NowCaption**。
2. 选择 **说话语言**，第一次使用时点击 **下载**。
3. 在场景中添加一个 **NowCaption 字幕** 源，在 **字幕来源** 中选择同一个音频源，然后设置样式。（它也可以替您为音频源开启 NowCaption。）

可选（在滤镜设置中）：要写入字幕的文本源、随直播流发送的字幕，以及录像旁边的字幕文件（默认开启）。

## 安装

从 Releases 页面下载适合您系统的安装包，然后像安装任何 OBS 插件一样安装：

- **Windows：** 解压到 `C:\ProgramData\obs-studio\plugins\`。如果是便携版 OBS（`obs64.exe --portable`），请把 `nowcaption-obs\bin\64bit\*` 复制到它的 `obs-plugins\64bit\` 文件夹，把 `nowcaption-obs\data\*` 复制到 `data\obs-plugins\nowcaption-obs\`。
- **macOS：** 打开 `.pkg`（它只为您的用户安装，位置是 `~/Library/Application Support/obs-studio/plugins`）。如果 macOS 因无法验证开发者而不打开它，请打开 **系统设置 → 隐私与安全性**，然后点击 **仍要打开**。OBS 第一次启动时，macOS 还可能询问 OBS 自带的虚拟摄像头：那是 OBS 的，不是 NowCaption 的。
- **Linux**（64 位电脑，glibc 2.38 或更新版本）：
  - **Ubuntu 24.04 或更新版本、Linux Mint 22、Pop!_OS 24.04 和 Zorin OS 18：** 安装 `.deb`（`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`）。在 Ubuntu 24.04 及基于它的系统上，系统自带的 OBS 太旧（30.0）：请先从 OBS 官方 PPA 安装 OBS（`sudo add-apt-repository ppa:obsproject/obs-studio` 和 `sudo apt install obs-studio`）。
  - **自带 OBS 的其他任何发行版**（Fedora、Arch Linux、CachyOS、EndeavourOS、Manjaro、openSUSE、NixOS 等）：把 `nowcaption-obs-*-user-folder.tar.xz` 解压到 `~/.config/obs-studio/plugins/`（`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`）。
  - **来自 Flathub 的 OBS**（Bazzite、SteamOS 或任何发行版）：改为把同一个包解压到 Flatpak 自己的文件夹 `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`。
  - **不支持：** Ubuntu 22.04 和 Debian 12（系统太旧）。Debian 13 自带的 OBS（30.2）也太旧：在 Debian 13 上请使用 Flathub 的 OBS。
  - 已测试的发行版列在[英文 README](../../README.md#tested-distributions)中。

语音引擎（sherpa-onnx 和 ONNX Runtime）内置在插件中，因此它可以与自带 ONNX Runtime 的其他插件同时使用（已在另一个这样做的字幕插件旁测试：[TEST-RESULTS.md](../TEST-RESULTS.md)）。

在您点击“下载”（或“检查新语言”）之前，插件不会下载任何东西。英语来自 NowCaption 的 Hugging Face 仓库（`huggingface.co/Techlm77/nowcaption-models`），其他语言来自 NowCaption 在 GitHub 上发布的版本。信任从何而来：英语的 SHA-256 值内置在插件中；其他语言的 SHA-256 值在语言列表中，该列表随插件提供，并在您点击“检查新语言”时通过 HTTPS 从 NowCaption 在 GitHub 上发布的版本更新。每个文件在使用前都会用其 SHA-256 校验，不匹配的文件不会被安装。（在 Windows 上，如果防火墙阻止 Windows 检查网站证书是否已被吊销，下载仍会继续，就像在网页浏览器中一样：已知被吊销的证书仍会被拒绝。）

NowCaption™ 是 Techlm77 的商标。
