# Maoyan: RK3568 Edge Streaming & Face-Triggered Door Access

Maoyan 是一个基于 Qt Widgets 的嵌入式应用，运行在 RK3568 设备上，提供本地摄像头预览与音视频推流（RTMP/RTC），并与阿里云 IoT 平台及后端人脸服务联动，实现：
- 人体传感唤醒 → 本地人脸识别 → 开锁或告警
- 云端远程查看 → 设备自动推流，退出后设备进入低功耗

## 功能
- 摄像头预览（不依赖 OpenGL），本地 UI 与推流编码并行
- RTMP 推流（H.264/AAC）、RTC 播放链路适配（服务端 SRS）
- 低延迟编码参数（gop=fps、禁 B 帧、zerolatency）
- 音频采集/播放：ALSA 双声道 48kHz
- 人体传感器触发（IO3_D3，示例用 sysfs 轮询）
- 人脸识别占位（可接 InsightFace），本地 SQLite faces.db
- 阿里云 IoT 框架：设备拉取云端人脸特征、接收远程查看/退出指令
- 轻睡眠管理（背光、帧缓冲 blank、CPU governor），空闲低功耗

## 目录结构
- Maoyan.pro：qmake 工程文件
- main.cpp / mainwindow.*：UI 与状态机（Sleeping/AwakeIdle/Streaming）
- rtmp_pusher.* / rtmp_puller.*：推流/拉流模块（FFmpeg/ALSA）
- sensorwatcher.*：人体传感器监听（示例 sysfs 轮询）
- facereco.*：人脸识别占位（替换为 InsightFace 接入）
- facesrepo.*：SQLite faces.db 读写与日志
- cloudmsgclient.*：阿里云 IoT 框架（MQTT/HTTP 拉取特征）
- powermanager.*：轻睡眠低功耗控制
- config.h：云服务器与设备配置（占位示例，勿提交真实密钥）

## 构建
依赖：
- Qt 5.15（Widgets/Multimedia/Network/Sql）
- FFmpeg dev（libavformat/libavcodec/libavutil/libswscale/libswresample）
- ALSA dev（libasound2-dev）

示例（Debian/Ubuntu）：
```
sudo apt install -y qtbase5-dev qtmultimedia5-dev libqt5sql5-sqlite \
    libavformat-dev libavcodec-dev libavutil-dev libswscale-dev libswresample-dev \
    libasound2-dev
qmake Maoyan.pro
make -j
```

## 运行
不依赖 X11，推荐 linuxfb：
```
QT_QPA_PLATFORM=linuxfb ./Maoyan
```
按键：
- 开始推流：触发 RTMP 推流并启动拉流播放
- 停止推流：停止 A/V 推流与拉流，进入 AwakeIdle；远程退出后进入轻睡眠

## 配置
编辑 config.h（占位值，勿提交真实密钥）：
- SRS/RTMP：SERVER_IP、RTMP_PORT、APP_NAME、STREAM 名称
- 音频设备：MIC_DEV、SPK_DEV（双声道）
- 阿里云 IoT：ALI_PRODUCT_KEY、ALI_DEVICE_NAME、ALI_DEVICE_SECRET、ALI_REGION
- 后端人脸特征拉取：FEATURES_PULL_URL

注意：
- 真实密钥请仅在设备端填入，不要提交到仓库；如需严格隔离，可改为使用 .env 并在代码中读取

## 阿里云 IoT 与人脸库同步
- CloudMsgClient::start：接入阿里云 IoT（MQTT），订阅远程查看/退出与更新人脸库指令
- handleIoTCommand(payload)：解析 JSON：
  - {"type":"remote_view_start"} → 触发推流
  - {"type":"remote_view_stop"} → 停止推流并进入睡眠
  - {"type":"update_faces"} → 执行 requestSyncFaces()
- requestSyncFaces()：HTTP GET FEATURES_PULL_URL，返回 JSON 数组：
```
[
  {"user_id":"u001","user_name":"张三","feature_blob":"BASE64","confidence":0.99},
  ...
]
```
- FacesRepo::updateFromJson：写入 /root/faces.db（BLOB base64→二进制）

## 人脸识别接入
- 将 facereco.* 替换为 InsightFace 接入：
  - 加载模型与特征库（faces.db），进行余弦相似度比对
  - FaceReco::recognize 返回 Known/Unknown
  - logRecognition 写入 recognition_logs
- 模型及大文件不要提交到仓库（见 .gitignore）

## 低功耗与唤醒
- 轻睡眠：空闲时关闭背光、blank FB、powersave governor，保留网络与 IoT 链路
- 唤醒：人体传感或远程查看 → exitLightSleep → 推流
- 深睡眠（可选）：需内核与驱动支持 wake source，默认不启用

## 注意事项
- 不要提交真实密钥和本地数据库：已在 .gitignore 屏蔽 faces.db、.env、模型等
- FFmpeg 许可证兼容：以动态链接方式使用，遵循各库许可证
- OpenGL 驱动异常情况下请用 linuxfb 渲染

## License
建议使用 MIT 或 Apache-2.0；如需，我可以添加 LICENSE 文件。
