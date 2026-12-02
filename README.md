# OBS Multistream — independent fork

Based on [SoraYuki's OBS Multiple RTMP Outputs](https://github.com/sorayuki/obs-multi-rtmp), upstream commit `11f14ef6b53db7404ef8af2a8905044cb4dea5cb`. Original authorship and GPLv2 license are retained. This fork is not affiliated with the upstream author.

## Development status

The initial baseline removes donation UI from the OBS dock and prepares a Linux build against the installed OBS SDK. Native additional-canvas support is planned, not implemented. The existing plugin binary and configuration identifiers are intentionally retained during baseline validation; do not install this build alongside the original Multi RTMP plugin. Stream keys are still stored in local profile JSON; avoid sharing that file or its backups.

## Local build: Ubuntu 26.04 AMD64 / OBS 33 PPA

Use the headers and CMake packages shipped with the installed OBS PPA package; do not install a conflicting distribution libobs-dev. Required build tools include CMake 3.28+, Ninja, a C++17-capable compiler, Qt6 development packages and SIMDe.

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_INSTALL_PREFIX=/usr \
  -DCMAKE_INSTALL_LIBDIR=lib/x86_64-linux-gnu \
  -Dlibobs_DIR=/usr/lib/x86_64-linux-gnu/cmake/libobs \
  -Dobs-frontend-api_DIR=/usr/lib/x86_64-linux-gnu/cmake/obs-frontend-api
cmake --build build --parallel 4
```

Compilation and runtime compatibility must be verified before release.

## Upstream documentation

# [Homepage / 主页](https://sorayuki.github.io/obs-multi-rtmp)

## 为什么首页是日语？ / Why is the homepage in Japanese?

因为最初是做给管人用的。

Because it's originally made for virtual Youtubers (VTubers).

# 声明 

近日发现百度贴吧有个叫 maggot 的用户在售卖此插件。咸鱼上也有，没得救了。 

本插件免费使用，作者不收取费用。 

举报之后百度贴吧找我要软件著作权证明，累不爱。 


# Announcement

This plugin is provided for free, without a fee. 

Recently a Baidu Tieba account 'maggot' is selling this plugin. Please, don't buy it.


# お知らせ

本プラグインは無償で提供されるものです。

最近、Baidu Tiebaに「maggot」というアカウント名のユーザーがこのプラグインを販売する行為をしています。

決して購入はしないでください。


# Donate

如果你觉得这个工具很有用想要捐赠，这里是链接。注意：这不是提需求的渠道。

このツールの開発に支援もとい投げ銭をしたいと思った方は以下のリンクからお願いします。(機能のリクエストは受け付けていません)

If you find this tool useful and want to doante, here is the link. (Please do not donate for feature requests.)

## [paypal / 贝宝](https://paypal.me/sorayuki0)

## alipay / 支付宝

![alipay](./docs/zhi.png) 

## wechat / 微信
![wechat](./docs/wechat.jpg)

## Build

This project uses obs-plugintemplate.   
Please refer to obs-plugintemplate to understand how it works.
