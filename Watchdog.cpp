#include "Watchdog.h"


Watchdog::Watchdog() {
  m_enabled = false;
}

void Watchdog::Begin(DispatchCallbackType* callback) {
  m_dispatchCallback = callback;
  m_lastTrigger = 0;
  m_timeout = 0;
  
}

void Watchdog::Command(String command) {
  String upperCommand = command;
  upperCommand.toUpperCase();

  String parameter = "";
  int pos = command.indexOf('=');
  if (pos != -1) {
    parameter = command.substring(pos + 1);
    upperCommand = upperCommand.substring(0, pos);
  }

  if (upperCommand == "PING") {
    m_lastTrigger = millis();
    delay(100);
    m_dispatchCallback("LGW ALIVE");

    if (parameter.length() > 0) {
      m_timeout = parameter.toInt();
    }
    else {
      m_timeout = 0;
    }
  }

}

void Watchdog::Handle() {
  if(m_timeout > 0) {
    // difference instead of m_lastTrigger + timeout: stays right when millis() wraps after 49.7 days
    if (millis() - m_lastTrigger > (unsigned long)m_timeout * 1000UL) {
      ESP.restart();
    }
  }
}

