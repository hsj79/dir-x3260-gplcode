#network SDk简介
组网network SDK为组网厂商提供快速适配移动杭研的数字家庭开放平台。包括IF3、IF5、IF6接口指导，文档说明了sdk的编译、依赖库的编译和厂商需要适配接口，log写入函数的使用等。
本项目提供基于 Linux 平台开发验证的 C SDK。

#开发环境
Network SDK 在 Linux 环境下的测试和验证，主要基于 Ubuntu 14 版本，gcc-4.8 (建议至少 gcc-4.7+)，openssl-1.0.2（版本需低于1.1.0,采用libcoap4.1.1库）。

#SDK 源码结构及说明
Network # 根目录
├── common #通用基础库，包括cJSON、本地log
├── doc    #适配说明书
├── lib    #开源库，包括coap、curl、MQTT库
├── network-if3  #if3目录
│   └── sdksrc   
│         ├── adapsdk   #if3 demo及厂商适配硬件实现部分
│         ├── inc       #if3 厂商查看使用的头文件
│         ├── protocal  #coap库的接口调用
│         └── sdk       #if3 接口代码
├── network-if5  #if5目录
│   └── sdksrc   
│         ├── adapsdk   #if5 demo及厂商适配硬件实现部分
│         └── sdk       #if5 接口代码
├── network-if6  #if6目录
│   └── sdksrc   
│         └── sdk       #if6 接口代码
├── ssl      #mqtt建立ssl连接需要证书目录
├── log.conf #用于配置log文件存放路径和log打印level
└── makefile #编译整个项目

#快速开始
Network sdk 根目录下执行:
	make，编译整个工程
	make network，生成可执行文件network
	执行:./network	
	
	make run，生成run目录（发布测试版本）
	make clean 清理编译生成文件及目录
	make distclean 清楚编译环境和编译生成文件及目录
