#ifndef CONFIG_H
#define CONFIG_H
#define SERVER_IP "8.138.30.247"
#define RTMP_PORT 1935
#define APP_NAME "live"
#define DEVICE_PUSH_STREAM "cat_eye_001"
#define PUSH_URL "rtmp://" SERVER_IP ":" + QString::number(RTMP_PORT) + "/" APP_NAME "/" DEVICE_PUSH_STREAM
#define APP_PUSH_AUDIO_STREAM "cat_eye_audio"
#define PULL_URL "rtmp://" SERVER_IP ":" + QString::number(RTMP_PORT) + "/" APP_NAME "/" APP_PUSH_AUDIO_STREAM
#define WEBRTC_PLAY_URL "webrtc://" SERVER_IP "/" APP_NAME "/" DEVICE_PUSH_STREAM
#define WEBRTC_PUSH_AUDIO_URL "webrtc://" SERVER_IP "/" APP_NAME "/" APP_PUSH_AUDIO_STREAM
#define MIC_DEV "plughw:CARD=Pro,DEV=0"
#define SPK_DEV "hw:0,0"
#define ALI_PRODUCT_KEY "yourProductKey"
#define ALI_DEVICE_NAME "yourDeviceName"
#define ALI_DEVICE_SECRET "yourDeviceSecret"
#define ALI_REGION "cn-shanghai"
#define ALI_IOT_HOST ALI_PRODUCT_KEY ".iot-as-mqtt." ALI_REGION ".aliyuncs.com"
#define FEATURES_PULL_URL "https://your-backend.example.com/api/faces/latest"
inline QString BuildPushUrl() { return QStringLiteral("rtmp://") + QStringLiteral(SERVER_IP) + QStringLiteral(":") + QString::number(RTMP_PORT) + QStringLiteral("/") + QStringLiteral(APP_NAME) + QStringLiteral("/") + QStringLiteral(DEVICE_PUSH_STREAM); }
inline QString BuildPullUrl() { return QStringLiteral("rtmp://") + QStringLiteral(SERVER_IP) + QStringLiteral(":") + QString::number(RTMP_PORT) + QStringLiteral("/") + QStringLiteral(APP_NAME) + QStringLiteral("/") + QStringLiteral(APP_PUSH_AUDIO_STREAM); }
#endif
