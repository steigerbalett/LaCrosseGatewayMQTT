#include "OTAUpdate.h"
#include "FirmwareInfo.h"
#include "Settings.h"
#include "Logger.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>
#include <bearssl/bearssl_hash.h>
#include <Updater.h>

// release files are only loaded from here; the device never takes a URL from the browser
#define GITHUB_DOWNLOAD_PREFIX "https://github.com/steigerbalett/LaCrosseGatewayMQTT/releases/download/"

void OTAUpdate::SetDebugMode(boolean mode) {
  m_debug = mode;
}

String OTAUpdate::Start(Logger *logger) {
  String result = "";
  WiFiClient client;

  Settings s;
  s.Read(logger);
  String otaServer = s.Get("otaServer", "");
  uint   otaPort   = s.GetInt("otaPort", 0);
  String otaURL    = s.Get("otaURL", "");

  ESPhttpUpdate.onStart([]() {
    Serial.println(F("[OTA] BIN-Update gestartet..."));
  });
  ESPhttpUpdate.onProgress([](int cur, int total) {
    if (total > 0) {
      int pct    = (cur * 100) / total;
      int filled = pct / 2;
      Serial.print(F("\r["));
      for (int i = 0; i < 50; i++) Serial.print(i < filled ? '=' : ' ');
      Serial.print(F("] "));
      Serial.print(pct);
      Serial.print(F("%"));
    }
  });
  ESPhttpUpdate.onEnd([]() {
    Serial.println(F("\n[OTA] BIN-Update fertig."));
  });
  ESPhttpUpdate.onError([](int err) {
    Serial.print(F("[OTA] BIN-Fehler: "));
    Serial.println(ESPhttpUpdate.getLastErrorString());
  });

  ESPhttpUpdate.rebootOnUpdate(false);

  t_httpUpdate_return updateResult =
      ESPhttpUpdate.update(client, otaServer, otaPort, otaURL);

  switch (updateResult) {
    case HTTP_UPDATE_FAILED:
      result = "FAILED: " + ESPhttpUpdate.getLastErrorString();
      break;
    case HTTP_UPDATE_NO_UPDATES:
      result = "Was up to date";
      break;
    case HTTP_UPDATE_OK:
      result = "OK";
      FirmwareInfo::RecordFlash(otaURL);
      delay(500);
      ESP.restart();
      break;
  }
  return result;
}

// -- Install from GitHub ------------------------------------------------------------------------

namespace {
  enum GitHubState : uint8_t { GH_IDLE, GH_PENDING, GH_DOWNLOADING, GH_DONE, GH_FAILED };

  GitHubState ghState = GH_IDLE;
  String ghTag;
  String ghFile;
  String ghSha256;          // 64 lower-case hex digits
  String ghMessage;
  size_t ghTotal = 0;
  size_t ghDone = 0;
  unsigned long ghLastData = 0;
  unsigned long ghFinishedAt = 0;
  BearSSL::WiFiClientSecure *ghClient = nullptr;
  HTTPClient *ghHttp = nullptr;
  br_sha256_context ghHash;
  uint8_t ghBuffer[1024];

  // TLS (16 KB receive buffer + BearSSL stack) and the 4 KB flash buffer of the updater
  const uint32_t GH_MIN_FREE_HEAP  = 30000;
  const uint32_t GH_MIN_FREE_BLOCK = 18000;
  const unsigned long GH_DATA_TIMEOUT = 20000;

  bool ValidTag(const String &tag) {
    if (tag.length() < 2 || tag.length() > 40 || tag[0] != 'v' || tag.indexOf("..") >= 0) return false;
    for (unsigned int i = 1; i < tag.length(); i++) {
      char c = tag[i];
      if (!isAlphaNumeric(c) && c != '.' && c != '-' && c != '_') return false;
    }
    return true;
  }

  bool ValidFile(const String &file) {
    if (file.length() < 5 || file.length() > 64 || !file.endsWith(".bin") || file.indexOf("..") >= 0) return false;
    for (unsigned int i = 0; i < file.length(); i++) {
      char c = file[i];
      if (!isAlphaNumeric(c) && c != '.' && c != '-' && c != '_') return false;
    }
    return true;
  }

  // "sha256:<hex>" as the GitHub API states it, or the bare hex value
  String NormalizeSha256(String sha) {
    sha.trim();
    sha.toLowerCase();
    if (sha.startsWith("sha256:")) sha = sha.substring(7);
    if (sha.length() != 64) return String();
    for (unsigned int i = 0; i < sha.length(); i++) {
      if (!isHexadecimalDigit(sha[i])) return String();
    }
    return sha;
  }

  void Cleanup() {
    if (ghHttp != nullptr) {
      ghHttp->end();
      delete ghHttp;
      ghHttp = nullptr;
    }
    if (ghClient != nullptr) {
      ghClient->stop();
      delete ghClient;
      ghClient = nullptr;
    }
  }

  void Fail(const String &message) {
    if (Update.isRunning()) {
      Update.end(false);   // not all data written: nothing is activated
    }
    Cleanup();
    ghMessage = message;
    ghState = GH_FAILED;
    Serial.print(F("[OTA] GitHub-Update fehlgeschlagen: "));
    Serial.println(message);
  }

  String JsonEscape(const String &text) {
    String result;
    result.reserve(text.length() + 8);
    for (unsigned int i = 0; i < text.length(); i++) {
      char c = text[i];
      if (c == '"' || c == '\\') { result += '\\'; result += c; }
      else if ((uint8_t)c < 0x20) result += ' ';
      else result += c;
    }
    return result;
  }

  void Connect() {
    uint32_t freeHeap = ESP.getFreeHeap();
    uint32_t freeBlock = ESP.getMaxFreeBlockSize();
    if (freeHeap < GH_MIN_FREE_HEAP || freeBlock < GH_MIN_FREE_BLOCK) {
      Fail(String(F("Zu wenig freier Speicher (")) + freeHeap + F(" Bytes, gr\u00f6\u00dfter Block ") + freeBlock +
           F(" Bytes). Bitte die Datei herunterladen und \u00fcber \"Firmware-Datei hochladen\" installieren."));
      return;
    }

    ghClient = new BearSSL::WiFiClientSecure();
    // no CA store on the ESP8266: the file is checked against the SHA-256 digest GitHub states for it
    ghClient->setInsecure();
    ghClient->setTimeout(15000);
    ghHttp = new HTTPClient();
    ghHttp->setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);   // github.com -> release-assets.githubusercontent.com
    ghHttp->setTimeout(15000);
    ghHttp->setUserAgent(F("LaCrosseGatewayMQTT"));

    String url = String(F(GITHUB_DOWNLOAD_PREFIX)) + ghTag + "/" + ghFile;
    Serial.print(F("[OTA] GitHub-Update: "));
    Serial.println(url);
    if (!ghHttp->begin(*ghClient, url)) {
      Fail(F("Verbindung zu GitHub nicht m\u00f6glich"));
      return;
    }
    int code = ghHttp->GET();
    if (code != HTTP_CODE_OK) {
      Fail(code > 0 ? String(F("GitHub antwortet mit HTTP ")) + code
                    : String(F("GitHub nicht erreichbar: ")) + HTTPClient::errorToString(code));
      return;
    }
    int size = ghHttp->getSize();
    if (size <= 0) {
      Fail(F("Dateigr\u00f6\u00dfe unbekannt"));
      return;
    }
    if (!Update.begin((size_t)size, U_FLASH)) {
      Fail(String(F("Update.begin: ")) + Update.getErrorString());
      return;
    }
    ghTotal = (size_t)size;
    ghDone = 0;
    br_sha256_init(&ghHash);
    ghLastData = millis();
    ghState = GH_DOWNLOADING;
  }

  void Receive() {
    WiFiClient *stream = ghHttp->getStreamPtr();
    // a few pieces per loop pass: the radio, MQTT and the web server keep running
    for (uint8_t round = 0; round < 4 && ghState == GH_DOWNLOADING; round++) {
      size_t available = stream != nullptr ? stream->available() : 0;
      if (available == 0) {
        if (stream == nullptr || !stream->connected()) {
          Fail(F("Verbindung zu GitHub abgebrochen"));
        } else if (millis() - ghLastData > GH_DATA_TIMEOUT) {
          Fail(F("Zeit\u00fcberschreitung beim Download"));
        }
        return;
      }
      size_t wanted = available;
      if (wanted > sizeof(ghBuffer)) wanted = sizeof(ghBuffer);
      if (wanted > ghTotal - ghDone) wanted = ghTotal - ghDone;
      int got = stream->read(ghBuffer, wanted);
      if (got <= 0) return;
      ghLastData = millis();
      br_sha256_update(&ghHash, ghBuffer, got);
      ghDone += got;

      if (ghDone < ghTotal) {
        if (Update.write(ghBuffer, got) != (size_t)got) {
          Fail(String(F("Schreiben fehlgeschlagen: ")) + Update.getErrorString());
        }
        continue;
      }

      // last piece: held back until the digest fits, without it the update is not finished
      // and Update.end() activates nothing
      uint8_t digest[32];
      br_sha256_out(&ghHash, digest);
      char hex[65];
      for (int i = 0; i < 32; i++) sprintf(hex + i * 2, "%02x", digest[i]);
      if (ghSha256 != hex) {
        Fail(String(F("SHA-256 stimmt nicht (erwartet ")) + ghSha256.substring(0, 12) + F("..., geladen ") +
             String(hex).substring(0, 12) + F("...). Firmware nicht installiert."));
        return;
      }
      if (Update.write(ghBuffer, got) != (size_t)got || !Update.end()) {
        Fail(String(F("Abschluss fehlgeschlagen: ")) + Update.getErrorString());
        return;
      }
      Cleanup();
      FirmwareInfo::RecordFlash(ghFile + " (" + ghTag + ")");
      ghMessage = F("Firmware gepr\u00fcft und installiert, Neustart ...");
      ghState = GH_DONE;
      ghFinishedAt = millis();
      Serial.println(F("[OTA] GitHub-Update fertig, SHA-256 ok."));
    }
  }
}

const char *OTAUpdate::DefaultAssetName() {
#if defined(ARDUINO_ESP8266_WEMOS_D1MINI) || defined(ARDUINO_ESP8266_WEMOS_D1MINIPRO) || defined(ARDUINO_ESP8266_WEMOS_D1MINILITE)
  return "LaCrosseGatewayMQTT_D1-Mini.bin";
#elif defined(ARDUINO_ESP8266_NODEMCU_ESP12E) || defined(ARDUINO_ESP8266_NODEMCU)
  return "LaCrosseGatewayMQTT_NodeMCUv2.bin";
#else
  return "LaCrosseGatewayMQTT_ESP8266-generic.bin";
#endif
}

bool OTAUpdate::GitHubBusy() {
  return ghState == GH_PENDING || ghState == GH_DOWNLOADING || ghState == GH_DONE;
}

String OTAUpdate::StartGitHub(const String &tag, const String &file, const String &sha256) {
  if (GitHubBusy()) return F("Es l\u00e4uft bereits ein Update");
  if (!ValidTag(tag)) return F("Ung\u00fcltiger Release-Tag");
  if (!ValidFile(file)) return F("Ung\u00fcltiger Dateiname");
  String sha = NormalizeSha256(sha256);
  if (sha.length() == 0) return F("GitHub nennt f\u00fcr diese Datei keine SHA-256-Pr\u00fcfsumme, bitte manuell installieren");
  if (WiFi.status() != WL_CONNECTED) return F("Kein WLAN");
  ghTag = tag;
  ghFile = file;
  ghSha256 = sha;
  ghMessage = F("Verbinde mit GitHub ...");
  ghTotal = 0;
  ghDone = 0;
  ghState = GH_PENDING;   // the connection is made in the next loop pass, after the answer to the browser
  return String();
}

void OTAUpdate::HandleGitHub() {
  switch (ghState) {
    case GH_PENDING:
      Connect();
      break;
    case GH_DOWNLOADING:
      Receive();
      break;
    case GH_DONE:
      // time for the page to fetch the last status
      if (millis() - ghFinishedAt > 3000) {
        delay(100);
        ESP.restart();
      }
      break;
    default:
      break;
  }
}

String OTAUpdate::GitHubStatusJson() {
  static const char *names[] = { "idle", "pending", "downloading", "done", "failed" };
  String json = F("{\"state\":\"");
  json += names[ghState];
  json += F("\",\"tag\":\"");      json += JsonEscape(ghTag);
  json += F("\",\"file\":\"");     json += JsonEscape(ghFile);
  json += F("\",\"done\":");        json += ghDone;
  json += F(",\"total\":");         json += ghTotal;
  json += F(",\"message\":\"");     json += JsonEscape(ghMessage);
  json += F("\"}");
  return json;
}
