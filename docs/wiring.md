# 接线

```
ESP32 开发板 (3.3V)
  GPIO21 ── SDA ── SSD1306 OLED (128x64, I2C, 0x3C)
  GPIO22 ── SCL ── SSD1306 OLED
  3V3    ── VCC ── OLED / DHT22
  GND    ── GND ── OLED / DHT22 / 按键一端
  GPIO4  ── DATA ─ DHT22 (数据脚接一个 10k 电阻到 3V3)
  GPIO0  ── 按键另一端 (BOOT 键，内部上拉，按下为低电平)
  GPIO2  ── 220Ω 电阻 ── LED ── GND (多数开发板自带 LED 已接 GPIO2)
```

## 常见问题

- OLED 黑屏：先查 I2C 地址是不是 0x3C，有些模块是 0x3D；再查 SDA/SCL 有没有接反。
- DHT22 读数是 nan：检查 10k 上拉电阻，检查数据脚是不是 GPIO4，通电后等 2 秒再读。
- Wi-Fi 连不上：2.4G 才能连，5G 不行；密码里的中文、特殊字符先换成纯英文数字试试。
- 时间不对：NTP 服务器用 ntp.aliyun.com，时区是 UTC+8，断网后时间会停在上次对时的值。
- 串口没输出：波特率选 115200，上传时按住 BOOT 键再点上传。
