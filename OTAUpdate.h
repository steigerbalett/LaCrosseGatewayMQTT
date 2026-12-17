#ifndef _OTAUPDATE_h
#define _OTAUPDATE_h

#pragma once
#include <Arduino.h>
#include <ESP8266httpUpdate.h>

class Logger;

class OTAUpdate {
public:
  void SetDebugMode(boolean mode);
  static String Start(Logger *logger);

  // Install a release file from GitHub. The web page loads the release list itself and sends
  // only the tag, the file name and the SHA-256 digest GitHub states for that file; the device
  // builds the URL (only releases of this repository) and checks the digest before the new
  // firmware is activated. Returns "" when the download was started, otherwise the reason.
  static String StartGitHub(const String &tag, const String &file, const String &sha256);
  // called from the main loop: loads the file in small pieces, the web server stays responsive
  static void HandleGitHub();
  static String GitHubStatusJson();
  static bool GitHubBusy();
  // release file built for this board (PlatformIO env of the release workflow)
  static const char *DefaultAssetName();

private:
  boolean m_debug = false;
};

#endif
