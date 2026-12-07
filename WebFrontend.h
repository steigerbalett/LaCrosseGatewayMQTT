#ifndef _WEBFRONTEND_h
#define _WEBFRONTEND_h

#pragma once
#include <Arduino.h>
#include <ESP8266WebServer.h>
#include "StateManager.h"
#include "Logger.h"
#include "Settings.h"
#include <functional>
#include <initializer_list>

typedef std::function<void(String)>   WFCommandCallbackType;
typedef std::function<String(void)>   WFHardwareCallbackType;

class WebFrontend {
public:
  WebFrontend(int port);

  void Begin(StateManager *stateManager, Logger *logger);
  void Handle();

  ESP8266WebServer *WebServer();
  void SetCommandCallback(WFCommandCallbackType callback);
  void SetHardwareCallback(WFHardwareCallbackType callback);
  void SetPassword(String password);
  bool IsAuthentified();
  bool RequestAllowed();     // like IsAuthentified, but sends nothing (upload callbacks)

private:
  ESP8266WebServer    m_webserver;
  int                 m_port;
  String              m_password;
  String              m_session;          // random session token, new at every boot and logout
  String              m_uploadFileName;   // /update_do: name of the uploaded .bin
  StateManager       *m_stateManager = nullptr;
  Logger             *m_logger       = nullptr;
  WFCommandCallbackType  m_commandCallback  = nullptr;
  WFHardwareCallbackType m_hardwareCallback = nullptr;

  void NewSession();
  bool HasSession();
  bool SameOrigin();
  String GetTop(const char *page = nullptr);
  String GetNavigation();
  String GetBottom();
  String GetDisplayName();
  String GetRedirectToRoot(String message = "");
  String BuildHardwareRow(String text1, String text2, String text3);
  String BuildRadioCard(Settings *settings, byte radioNbr);
  String SavePartial(std::initializer_list<String> keys);
  String SaveSelectedKeys(const char** keys, byte count, bool reboot);
};

#endif
