/*
 * This program is free software; you can use it, redistribute it
 * and / or modify it under the terms of the GNU General Public License
 * (GPL) as published by the Free Software Foundation; either version 3
 * of the License or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 *  WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program, in a file called gpl.txt or license.txt.
 *  If not, write to the Free Software Foundation Inc.,
 *  59 Temple Place - Suite 330, Boston, MA  02111-1307 USA
 */
#include "helper.h"

#include <ArduinoJson.h>
#include <LittleFS.h>

namespace {
constexpr const char *RECENT_EVENTS_FILE = "/recent_events.json";
constexpr size_t RECENT_EVENTS_CAP = 32;

void appendRecentEvent(fs::FS &fs,
                       const char *level,
                       const char *component,
                       const char *action,
                       const char *reason,
                       unsigned long durationMs,
                       const char *fromState,
                       const char *toState) {
    JsonDocument doc;

    File file = fs.open(RECENT_EVENTS_FILE, FILE_READ);
    if (file) {
        deserializeJson(doc, file);
        file.close();
    }

    JsonArray events = doc.is<JsonArray>() ? doc.as<JsonArray>() : doc.to<JsonArray>();
    JsonObject event = events.add<JsonObject>();
    event["ms"] = millis();
    event["level"] = level;
    event["component"] = component;
    event["action"] = action;
    event["reason"] = reason;
    if (durationMs > 0) {
        event["duration_ms"] = durationMs;
    }
    if (fromState != nullptr && fromState[0] != '\0') {
        event["from"] = fromState;
    }
    if (toState != nullptr && toState[0] != '\0') {
        event["to"] = toState;
    }

    while (events.size() > RECENT_EVENTS_CAP) {
        events.remove(0);
    }

    file = fs.open(RECENT_EVENTS_FILE, FILE_WRITE);
    if (!file) {
        return;
    }

    serializeJson(doc, file);
    file.close();
}
}

String getVersion() {
    auto version = String(BUILD_GIT_BRANCH);
    if (!version.startsWith("v")) {
        version += " (" + String(BUILD_GIT_COMMIT_HASH) + ")";
    }
    return version;
}

std::vector<std::string> split(const std::string &s, const std::string &delimiter) {
    size_t pos_start = 0, pos_end, delim_len = delimiter.length();
    std::vector<std::string> res;

    while ((pos_end = s.find(delimiter, pos_start)) != std::string::npos) {
        std::string token = s.substr(pos_start, pos_end - pos_start);
        pos_start = pos_end + delim_len;
        res.push_back(token);
    }

    res.push_back(s.substr(pos_start));
    return res;
}

void parseBytes(const char *str, const char sep, byte *bytes, const int maxBytes, const int base) {
    for (int i = 0; i < maxBytes; i++) {
        bytes[i] = strtoul(str, nullptr, base);
        str = strchr(str, sep);
        if (str == nullptr || *str == '\0') {
            break;
        }
        str++;
    }
}

std::string stripChars(const std::string &str) {
    std::string result;
    result.reserve(str.size());
    for (char c : str) {
        if (isalnum(c) || c == '_' || c == '-') {
            result += c;
        }
    }
    return result;
}

void logEvent(const char *level,
              const char *component,
              const char *action,
              const char *reason,
              unsigned long durationMs) {
    Serial.printf("[event] level=%s component=%s action=%s reason=%s duration_ms=%lu\n",
                  level,
                  component,
                  action,
                  reason,
                  durationMs);
    appendRecentEvent(LittleFS, level, component, action, reason, durationMs, "", "");
}

void logTransition(const char *component,
                   const char *fromState,
                   const char *toState,
                   const char *reason) {
    Serial.printf("[transition] component=%s from=%s to=%s reason=%s\n",
                  component,
                  fromState,
                  toState,
                  reason);
    appendRecentEvent(LittleFS, "info", component, "transition", reason, 0, fromState, toState);
}

void logWatchdog(const char *component,
                 const char *action,
                 unsigned long durationMs,
                 unsigned long thresholdMs) {
    if (durationMs <= thresholdMs) {
        return;
    }

    Serial.printf("[watchdog] component=%s action=%s duration_ms=%lu threshold_ms=%lu\n",
                  component,
                  action,
                  durationMs,
                  thresholdMs);
    appendRecentEvent(LittleFS, "warn", component, action, "watchdog_threshold_exceeded", durationMs, "", "");
}

std::string readRecentEvents(fs::FS &fs) {
    File file = fs.open(RECENT_EVENTS_FILE, FILE_READ);
    if (!file || file.isDirectory()) {
        return "[]";
    }

    std::string payload;
    while (file.available()) {
        payload.push_back(static_cast<char>(file.read()));
    }
    file.close();

    return payload.empty() ? "[]" : payload;
}
