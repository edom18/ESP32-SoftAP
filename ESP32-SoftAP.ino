#include <WiFi.h>
#include <WebServer.h>

#include "FS.h"
#include "SD.h"

#define WIFI_SSID "ESP32-softAP"    /* SSID */
#define WIFI_PWD "12345678"           /* パスワード */

WebServer server(80);                   /* ポート80で宣言 */
IPAddress ip( 192, 168, 0, 1 );         /* ESP32のIPアドレス */
IPAddress subnet( 255, 255, 255, 0 );   /* サブネットマスク */

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("Starting WiFi...");

  /* softAPモードに設定 */
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_SSID, WIFI_PWD);
  delay(100);
  WiFi.softAPConfig(ip, ip, subnet);
  // WiFi.setTxPower(WIFI_POWER_19_5dBm);
  // int tx_power = WiFi.getTxPower(); // デフォルトの送信出力取得 19.5dBmだと78
  // Serial.printf("\nUpdated TxPower: %d\n", tx_power);

  if (!SD.begin(21)) {
    Serial.println("SD mount failed");
    return;
  }

  /* ルートにアクセスされた時の処理の設定 */
  server.on("/", []() {
    server.send(
      200,
      "text/html",
      "<h1>Hello! Web Server!</h1>");
  });

  server.on("/list", []() {
    File root = SD.open("/");
    File file = root.openNextFile();

    Serial.println(file);
    while (file) {
      Serial.println(file.name());
      file = root.openNextFile();
    }

    server.send(200, "text/html", "<h1>list</h1>");
  });

  server.on("/image1.png", []() {
    File file = SD.open("/image1.png", FILE_READ);
    server.streamFile(file, "image/png");
    file.close();
  });

  Serial.println("Started WiFi.");

  /* Webサーバーの起動 */
  server.begin();
}

void loop() {
  /* クライアントからアクセスがあった時の処理 */
  server.handleClient();
}