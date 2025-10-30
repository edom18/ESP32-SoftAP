#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>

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
    File html = SD.open("/Web/list.html");
    server.streamFile(html, "text/html");
    html.close();
  });

  server.on("/get-list", []() {
    File root = SD.open("/Thumbnails");
    if (!root || !root.isDirectory()) {
      server.send(500, "application/json", "{\"error\":\"Cannot open /Thumbnails\"}");
      return;
    }

    // JSON 構築
    DynamicJsonDocument doc(1024);
    JsonArray data = doc.createNestedArray("data");

    File file = root.openNextFile();

    while (file) {
      String name = file.name();
      // 例: /Thumbnails/thumbnail3.jpg から 3 を取り出す
      int startIdx = name.lastIndexOf("thumbnail");
      int endIdx = name.lastIndexOf(".");
      if (startIdx != -1 && endIdx != -1 && endIdx > startIdx + 9) {
        String numberStr = name.substring(startIdx + 9, endIdx);
        int id = numberStr.toInt();
        JsonObject obj = data.createNestedObject();
        obj["thumbnail"] = id;
        obj["image"] = id;
      }
      file.close();
      file = root.openNextFile();
    }

    String json;
    serializeJson(doc, json);
    Serial.println(json);

    server.send(200, "application/json", json);
  });

  server.on("/get-thumbnail", []() {
    Serial.println("Accessed /get-thumbnail.");

    if (!server.hasArg("id")) {
      Serial.println("Missing id parameter.");
      server.send(400, "application/json", "{\"error\":\"Missing id parameter\"}");
      return;
    }

    int id = server.arg("id").toInt();
    String path = "/Thumbnails/thumbnail" + String(id) + ".jpg";

    if (!SD.exists(path)) {
      Serial.println("File not found. ID: [" + String(id) +"]");
      server.send(404, "application/json", "{\"error\":\"File not found\"}");
      return;
    }

    File file = SD.open(path, FILE_READ);
    if (!file) {
      server.send(500, "application/json", "{\"error\":\"Failed to open file\"}");
      return;
    }

    server.streamFile(file, "image/jpg");
    file.close();
  });

  server.on("/get-image", []() {
    Serial.println("Accessed /get-image.");
    
    if (!server.hasArg("id")) {
      Serial.println("Missing id parameter.");
      server.send(400, "application/json", "{\"error\":\"Missing id parameter\"}");
      return;
    }

    int id = server.arg("id").toInt();
    String path = "/Photos/image" + String(id) + ".jpg";

    if (!SD.exists(path)) {
      Serial.println("File not found. ID: [" + String(id) +"]");
      server.send(404, "application/json", "{\"error\":\"File not found\"}");
      return;
    }

    File file = SD.open(path, FILE_READ);
    if (!file) {
      server.send(500, "application/json", "{\"error\":\"Failed to open file\"}");
      return;
    }

    server.streamFile(file, "image/jpg");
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