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

#include "obd.h"

#include <OBDStates.h>
#include <ExprParser.h>
#include "helper.h"

OBDClass::OBDClass() : OBDStates(&elm327), elm327() {
    protocol = AUTOMATIC;

    addCustomFunction("afRatio", [](const double fuelType) {
        switch (static_cast<int>(fuelType)) {
            case FUEL_TYPE_METHANOL:
                return AF_RATIO_METHANOL;
            case FUEL_TYPE_ETHANOL:
                return AF_RATIO_ETHANOL;
            case FUEL_TYPE_DIESEL:
                return AF_RATIO_DIESEL;
            case FUEL_TYPE_LPG:
            case FUEL_TYPE_CNG:
                return AF_RATIO_GAS;
            case FUEL_TYPE_PROPANE:
                return AF_RATIO_PROPANE;
            case FUEL_TYPE_ELECTRIC:
                return 0.0;
            default:
                return AF_RATIO_GASOLINE;
        }
    });
    addCustomFunction("density", [](const double fuelType)-> double {
        switch (static_cast<int>(fuelType)) {
            case FUEL_TYPE_METHANOL:
                return DENSITY_METHANOL;
            case FUEL_TYPE_ETHANOL:
                return DENSITY_ETHANOL;
            case FUEL_TYPE_DIESEL:
                return DENSITY_DIESEL;
            case FUEL_TYPE_LPG:
            case FUEL_TYPE_CNG:
                return DENSITY_GAS;
            case FUEL_TYPE_PROPANE:
                return DENSITY_PROPANE;
            case FUEL_TYPE_ELECTRIC:
                return 0.0;
            default:
                return DENSITY_GASOLINE;
        }
    });
    addCustomFunction("numDTCs", [&](const double numCodes)-> double {
        int numDTCs = 0;
        if (static_cast<u_int8_t>(numCodes) > 0) {
            elm327.currentDTCCodes();
            if (elm327.nb_rx_state == ELM_SUCCESS) {
                dtcsRead = true;
                dtcs.clear();
                numDTCs = static_cast<int>(elm327.DTC_Response.codesFound);
                if (numDTCs > 0) {
                    for (int i = 0; i < numDTCs; i++) {
                        dtcs.add(elm327.DTC_Response.codes[i]);
                    }
                }
            }
        }
        return numDTCs;
    });

    setVariableResolveFunction([&](const char *varName)-> double {
        if (varName != nullptr) {
            if (varName[0] == '$') {
                varName++;
            }

            if (std::strcmp(varName, "millis") == 0) {
                return millis();
            }
            size_t pos = 0;
            string vstr = varName;
            if ((pos = vstr.find('.')) != string::npos) {
                string vn = vstr.substr(0, pos);
                string op = vstr.substr(pos + 1);

                auto *state = getStateByName(vn.c_str());
                if (state != nullptr) {
                    if (op == "pu") {
                        return state->getPreviousUpdate();
                    }
                    if (op == "lu") {
                        return state->getLastUpdate();
                    }

                    if (op.substr(0, 1) == "b" && op.length() > 1 && (
                            state->valueType() == OBD_STATE_TYPE_INT || state->valueType() == OBD_STATE_TYPE_FLOAT)) {
                        if (state->getPayload() != nullptr) {
                            size_t si = op.find(':');
                            int i = strtol(
                                (si != string::npos ? op.substr(1, si - 1) : op.substr(1)).c_str(),
                                nullptr,
                                10);
                            int j = si != string::npos ? strtol(op.substr(si + 1).c_str(), nullptr, 10) : i + 1;
                            if (j - i <= 8) {
                                int sidx = (i - 1) * 2;
                                int eidx = (j - 1) * 2;
                                if (sidx > 0 && eidx > sidx && sidx <= strlen(state->getPayload()) && eidx <= strlen(
                                        state->getPayload())) {
                                    string bstr = string(state->getPayload()).substr(sidx, eidx - sidx);
                                    return strtol(bstr.c_str(), nullptr, 16);
                                }
                                Serial.println("Index out of bound");
                            } else {
                                Serial.println("Range overflows double");
                            }
                        } else {
                            log_v("Payload was empty");
                        }
                    }

                    if (op == "ov" && state->valueType() == OBD_STATE_TYPE_INT) {
                        auto *is = reinterpret_cast<OBDStateInt *>(state);
                        return is->getOldValue();
                    }
                    if (op == "ov" && state->valueType() == OBD_STATE_TYPE_FLOAT) {
                        auto *is = reinterpret_cast<OBDStateFloat *>(state);
                        return is->getOldValue();
                    }
                    if (op == "ov" && state->valueType() == OBD_STATE_TYPE_BOOL) {
                        auto *is = reinterpret_cast<OBDStateBool *>(state);
                        return is->getOldValue();
                    }
                }
            } else {
                return getStateValue(varName);
            }
        }

        return 0.0;
    });
}

bool OBDClass::parseJSON(std::string &json) {
    bool success = false;
    JsonDocument doc;
    if (!deserializeJson(doc, json)) {
        readJSON(doc);
        success = true;
    }

    return success;
}

template<typename T>
void OBDClass::fromJSON(T *state, JsonDocument &doc) {
    state->setEnabled(doc["enabled"].as<bool>());
    state->setVisible(doc["visible"].as<bool>());

    if (state->getType() == obd::READ) {
        if (!doc["readFunc"].isNull()) {
            setReadFuncByName<T>(doc["readFunc"].as<std::string>().c_str(), state);
        } else if (!doc["pid"].isNull()) {
            state->setPIDSettings(
                doc["pid"]["service"].as<uint8_t>(),
                doc["pid"]["pid"].as<uint16_t>(),
                doc["pid"]["header"].as<uint32_t>(),
                doc["pid"]["numResponses"].as<uint8_t>(),
                doc["pid"]["numExpectedBytes"].as<uint8_t>(),
                doc["pid"]["responseFormat"].as<obd::OBDResponseFormat>(),
                !doc["pid"]["scaleFactor"].isNull() ? doc["pid"]["scaleFactor"].as<std::string>().c_str() : "1",
                doc["pid"]["bias"].as<float>()
            );
        }
    } else if (state->getType() == obd::CALC) {
        if (!doc["expr"].isNull()) {
            state->setCalcExpression(doc["expr"].as<std::string>().c_str());
        }
    }

    if (!doc["value"]["format"].isNull()) {
        state->setValueFormat(doc["value"]["format"].as<std::string>().c_str());
    }
    if (!doc["value"]["func"].isNull()) {
        setFormatFuncByName<T>(doc["value"]["func"].as<std::string>().c_str(), state);
    } else if (!doc["value"]["expr"].isNull()) {
        state->setValueFormatExpression(doc["value"]["expr"].as<std::string>().c_str());
    }

    // is reset by setPIDSettings
    state->setUpdateInterval(doc["interval"].as<long>());
}

bool OBDClass::readStates(FS &fs) {
    bool success = false;

    File file = fs.open(STATES_FILE, FILE_READ);
    if (file && !file.isDirectory()) {
        JsonDocument doc;
        if (!deserializeJson(doc, file)) {
            readJSON(doc);
            success = true;
        }
        file.close();
    }

    return success;
}

std::string OBDClass::buildJSON() {
    std::string payload;

    JsonDocument doc;
    writeJSON(doc);
    serializeJson(doc, payload);

    return payload;
}

void OBDClass::readJSON(JsonDocument &doc) {
    clearStates();
    const JsonArray array = doc.as<JsonArray>();
    for (JsonDocument stateObj: array) {
        if (stateObj["valueType"] == OBD_STATE_TYPE_BOOL) {
            auto *state = new OBDStateBool(
                stateObj["type"].as<obd::OBDStateType>(),
                stateObj["name"].as<std::string>().c_str(),
                stateObj["description"].as<std::string>().c_str(),
                !stateObj["icon"].isNull() ? stateObj["icon"].as<std::string>().c_str() : "",
                !stateObj["unit"].isNull() ? stateObj["unit"].as<std::string>().c_str() : "",
                !stateObj["deviceClass"].isNull() ? stateObj["deviceClass"].as<std::string>().c_str() : "",
                stateObj["measurement"].as<bool>(),
                stateObj["diagnostic"].as<bool>()
            );
            fromJSON(state, stateObj);
            addState(state);
        } else if (stateObj["valueType"] == OBD_STATE_TYPE_FLOAT) {
            auto *state = new OBDStateFloat(
                stateObj["type"].as<obd::OBDStateType>(),
                stateObj["name"].as<std::string>().c_str(),
                stateObj["description"].as<std::string>().c_str(),
                !stateObj["icon"].isNull() ? stateObj["icon"].as<std::string>().c_str() : "",
                !stateObj["unit"].isNull() ? stateObj["unit"].as<std::string>().c_str() : "",
                !stateObj["deviceClass"].isNull() ? stateObj["deviceClass"].as<std::string>().c_str() : "",
                stateObj["measurement"].as<bool>(),
                stateObj["diagnostic"].as<bool>()
            );
            fromJSON(state, stateObj);
            addState(state);
        } else if (stateObj["valueType"] == OBD_STATE_TYPE_INT) {
            auto *state = new OBDStateInt(
                stateObj["type"].as<obd::OBDStateType>(),
                stateObj["name"].as<std::string>().c_str(),
                stateObj["description"].as<std::string>().c_str(),
                !stateObj["icon"].isNull() ? stateObj["icon"].as<std::string>().c_str() : "",
                !stateObj["unit"].isNull() ? stateObj["unit"].as<std::string>().c_str() : "",
                !stateObj["deviceClass"].isNull() ? stateObj["deviceClass"].as<std::string>().c_str() : "",
                stateObj["measurement"].as<bool>(),
                stateObj["diagnostic"].as<bool>()
            );
            fromJSON(state, stateObj);
            addState(state);
        }
    }
}

void OBDClass::writeJSON(JsonDocument &doc) {
    std::vector<OBDState *> states{};
    getStates([](const OBDState *) {
        return true;
    }, states);
    for (OBDState *state: states) {
        JsonDocument stateObj;
        state->toJSON(stateObj);
        doc.add(stateObj);
    }
}

bool OBDClass::writeStates(FS &fs) {
    bool success = false;

    File file = fs.open(STATES_FILE, FILE_WRITE);
    if (!file) {
        Serial.println("Failed to open file settings.json for writing.");
        return false;
    }

    JsonDocument doc;
    writeJSON(doc);
    success = serializeJson(doc, file);

    file.close();

    return success;
}

template<typename T>
T *OBDClass::setReadFuncByName(const char *funcName, T *state) {
    if (strcmp(funcName, "batteryVoltage") == 0 && strcmp(state->valueType(), OBD_STATE_TYPE_FLOAT) == 0) {
        state
                ->withReadFuncName("batteryVoltage")
                ->withReadFunc([&]() {
                    return elm327.batteryVoltage();
                });
    }

    return state;
}

template<typename T>
T *OBDClass::setFormatFuncByName(const char *funcName, T *state) {
    if (strcmp(state->valueType(), OBD_STATE_TYPE_INT) == 0) {
        auto *is = reinterpret_cast<OBDStateInt *>(state);
        if (strcmp(funcName, "toBitStr") == 0) {
            is
                    ->withValueFormatFuncName("toBitStr")
                    ->withValueFormatFunc([](const int value) {
                        char str[33];
                        snprintf(str, sizeof(str), "%s", std::bitset<32>(value).to_string().c_str());
                        return strdup(str);
                    });
        } else if (strcmp(funcName, "toMiles") == 0) {
            is
                    ->withValueFormatFuncName("toMiles")
                    ->withValueFormatFunc([](const int value) {
                        char str[16];
                        snprintf(str, sizeof(str), "%d", static_cast<int>(static_cast<float>(value) / KPH_TO_MPH));
                        return strdup(str);
                    });
        } else if (strcmp(funcName, "payload") == 0) {
            is
                    ->withValueFormatFuncName("payload")
                    ->withValueFormatFunc([is](const int value) {
                        return strdup(is->getPayload());
                    });
        }
    } else if (strcmp(state->valueType(), OBD_STATE_TYPE_FLOAT) == 0) {
        auto *is = reinterpret_cast<OBDStateFloat *>(state);
        if (strcmp(funcName, "toMiles") == 0) {
            is
                    ->withValueFormatFuncName("toMiles")
                    ->withValueFormatFunc([](const float value) {
                        char str[16];
                        snprintf(str, sizeof(str), "%4.2f", value / KPH_TO_MPH);
                        return strdup(str);
                    });
        } else if (strcmp(funcName, "toGallons") == 0) {
            is
                    ->withValueFormatFuncName("toGallons")
                    ->withValueFormatFunc([](const float value) {
                        char str[16];
                        snprintf(str, sizeof(str), "%4.2f", value / LITER_TO_GALLON);
                        return strdup(str);
                    });
        } else if (strcmp(funcName, "toMPG") == 0) {
            is
                    ->withValueFormatFuncName("toMPG")
                    ->withValueFormatFunc([&](const float value) {
                        char str[16];
                        snprintf(str, sizeof(str), "%4.2f", value == 0.0f ? 0.0f : 235.214583333333f / value);
                        return strdup(str);
                    });
        } else if (strcmp(funcName, "payload") == 0) {
            is
                    ->withValueFormatFuncName("payload")
                    ->withValueFormatFunc([is](const float value) {
                        return strdup(is->getPayload());
                    });
        }
    }
    return state;
}

int DTCs::getCount() const {
    return static_cast<int>(v_codes.size());
}

std::string *DTCs::getCode(int i) {
    if (i < 0) {
        return nullptr;
    }
    return &v_codes[i];
}

bool DTCs::add(const std::string &code) {
    bool found = false;
    for (const auto &c: v_codes) {
        if (c == code) return false;
    }

    v_codes.push_back(code);
    return true;
}

void DTCs::clear() {
    v_codes.clear();
}

#ifndef USE_BLE
void OBDClass::BTEvent(esp_spp_cb_event_t event, esp_spp_cb_param_t *param) {
    if (event == ESP_SPP_CLOSE_EVT) {
        Serial.println("Bluetooth disconnected.");

        if (OBD.initDone && !OBD.stopConnect) {
            OBD.scheduleReconnect();
        }
    }
}

BTScanResults *OBDClass::discoverBtDevices() {
    serialBt.discoverClear();

    Serial.println("Discover Bluetooth devices...");

    BTScanResults *btDeviceList = serialBt.getScanResults(); // maybe accessing from different threads!
    if (serialBt.discoverAsync([](BTAdvertisedDevice *pDevice) {
        Serial.printf(">>>>>>>>>>>Found a new device: %s\n", pDevice->toString().c_str());
    })) {
        const unsigned long scanStart = millis();
        const unsigned long deadline = scanStart + BT_DISCOVER_TIME;
        while (!stopConnect && static_cast<long>(millis() - deadline) < 0) {
            delay(100);
        }
        Serial.print("Stopping discover...");
        serialBt.discoverAsyncStop();
        Serial.println("stopped");
        logWatchdog("obd", "bt_discovery", millis() - scanStart, 5000);
        delay(5000);

        if (btDeviceList->getCount() > 0) {
            return btDeviceList;
        }
    }

    return nullptr;
}
#endif

#ifdef USE_BLE
void OBDClass::onBLEDisconnect() {
    Serial.println("Bluetooth LE disconnected.");

    if (OBD.initDone && !OBD.stopConnect) {
        OBD.scheduleReconnect();
    }
}

BLEScanResultsSet *OBDClass::discoverBLEDevices() {
    serialBLE.discoverClear();

    BLEScanResultsSet *bleDeviceList = serialBLE.getScanResults();
    Serial.println("Discover Bluetooth LE devices...");
    if (serialBLE.discoverAsync([](const NimBLEAdvertisedDevice *pDevice) {
        Serial.printf(">>>>>>>>>>>Found a new device: %s\n", pDevice->toString().c_str());
    })) {
        const unsigned long scanStart = millis();
        const unsigned long deadline = scanStart + BT_DISCOVER_TIME;
        while (!stopConnect && static_cast<long>(millis() - deadline) < 0) {
            delay(100);
        }
        Serial.print("Stopping discover...");
        serialBLE.discoverAsyncStop();
        Serial.println("stopped");
        logWatchdog("obd", "ble_discovery", millis() - scanStart, 5000);
        delay(5000);

        if (bleDeviceList != nullptr && bleDeviceList->getCount() > 0) {
            return bleDeviceList;
        }
    }

    return nullptr;
}
#endif

void OBDClass::resetTransport() {
    connectedBTAddress.clear();
    elm327.connected = false;
#ifdef USE_BLE
    serialBLE.disconnect();
    delay(250);
    serialBLE.end();
#else
    serialBt.disconnect();
    delay(250);
    serialBt.end();
#endif
    delay(250);
}

void OBDClass::scheduleReconnect() {
    reconnectPending = true;
    reconnectAt = millis() + 2000;
    connectedBTAddress.clear();
    elm327.connected = false;
    logTransition("obd", "connected", "reconnecting", "transport_disconnected");

    if (connectErrorCallback) {
        connectErrorCallback();
    }
}

void OBDClass::begin(const String &devName, const String &devMac, const char protocol,
                     const bool checkPidSupport, const bool debug, const bool specifyNumResponses) {
    this->devName = devName;
    this->devMac = devMac;
    this->protocol = protocol;
    this->checkPidSupport = checkPidSupport;
    this->debug = debug;
    this->specifyNumResponses = specifyNumResponses;
    stopConnect = false;
    reconnectPending = false;
    reconnectAt = 0;
#ifdef USE_BLE
    serialBLE.onDisconnect(onBLEDisconnect);
#else
    serialBt.register_callback(BTEvent);
#endif
}

void OBDClass::end() {
    stopConnect = true;
    reconnectPending = false;
    reconnectAt = 0;
#ifdef USE_BLE
    serialBLE.disconnect();
    serialBLE.end();
#else
    serialBt.disconnect();
    serialBt.end();
#endif
}

void OBDClass::connect(bool reconnect) {
    stopConnect = false;
    if (reconnect && !initDone) {
        return;
    }

    while (!stopConnect) {
        reconnectPending = false;
        reconnectAt = 0;

        if (reconnect) {
            resetTransport();
        }

#ifdef USE_BLE
        if (!serialBLE.begin("OBD2MQTT")) {
            Serial.println("========== serialBLE failed! Retrying...");
            logEvent("error", "obd", "transport_begin_failed", "serial_ble_begin_failed");
            delay(BT_DISCOVER_TIME);
            continue;
        }
#else
        if (!serialBt.begin("OBD2MQTT", true)) {
            Serial.println("========== serialBT failed! Retrying...");
            logEvent("error", "obd", "transport_begin_failed", "serial_bt_begin_failed");
            delay(BT_DISCOVER_TIME);
            continue;
        }
#endif

        bool phase1Connected = false;

        if (devMac.isEmpty()) {
#ifdef USE_BLE
            BLEScanResultsSet *bleDeviceList = discoverBLEDevices();

            if (bleDeviceList == nullptr) {
                Serial.println("Didn't find any devices");
                logEvent("warn", "obd", "discovery_failed", "ble_device_not_found");
            } else {
                NimBLEAddress addr = NimBLEAddress();

                if (devDiscoveredCallback != nullptr && bleDeviceList->getCount() != 0) {
                    devDiscoveredCallback(bleDeviceList);
                }

                Serial.printf("Search device: %s\n", devName.c_str());
                for (int i = 0; i < bleDeviceList->getCount(); i++) {
                    NimBLEAdvertisedDevice *device = bleDeviceList->getDevice(i);
                    if (strcmp(device->getName().c_str(), devName.c_str()) == 0) {
                        Serial.printf(" ----- %s  %s %d\n", device->getAddress().toString().c_str(),
                                      device->getName().c_str(), device->getRSSI());
                        addr = NimBLEAddress(device->getAddress());
                    }
                }

                if (!stopConnect && addr) {
                    Serial.printf("connecting to %s\n", addr.toString().c_str());
                    const unsigned long connectStart = millis();
                    if (serialBLE.connect(addr)) {
                        connectedBTAddress = addr.toString();
                        phase1Connected = true;
                    }
                    logWatchdog("obd", "ble_transport_connect", millis() - connectStart, 3000);
                }
            }
#else
            BTScanResults *btDeviceList = discoverBtDevices();

            if (btDeviceList == nullptr) {
                Serial.println("Didn't find any devices");
                logEvent("warn", "obd", "discovery_failed", "bt_device_not_found");
            } else {
                BTAddress addr;
                int channel = 0;

                if (devDiscoveredCallback != nullptr && btDeviceList->getCount() != 0) {
                    devDiscoveredCallback(btDeviceList);
                }

                Serial.printf("Search device: %s\n", devName.c_str());
                for (int i = 0; i < btDeviceList->getCount(); i++) {
                    BTAdvertisedDevice *device = btDeviceList->getDevice(i);
                    if (strcmp(device->getName().c_str(), devName.c_str()) == 0) {
                        Serial.printf(" ----- %s  %s %d\n", device->getAddress().toString().c_str(),
                                      device->getName().c_str(), device->getRSSI());
                        const unsigned long channelsStart = millis();
                        std::map<int, std::string> channels = serialBt.getChannels(device->getAddress());
                        logWatchdog("obd", "bt_get_channels", millis() - channelsStart, 3000);
                        Serial.printf("scanned for services, found %d\n", channels.size());
                        for (auto const &entry: channels) {
                            Serial.printf("     channel %d (%s)\n", entry.first, entry.second.c_str());
                        }
                        if (!channels.empty()) {
                            addr = device->getAddress();
                            channel = channels.begin()->first;
                        }
                    }
                }

                if (!stopConnect && addr) {
                    Serial.printf("connecting to %s - %d\n", addr.toString().c_str(), channel);
                    const unsigned long connectStart = millis();
                    if (serialBt.connect(addr, channel, ESP_SPP_SEC_NONE, ESP_SPP_ROLE_SLAVE)) {
                        connectedBTAddress = addr.toString().c_str();
                        phase1Connected = true;
                    }
                    logWatchdog("obd", "bt_transport_connect", millis() - connectStart, 3000);
                }
            }
#endif
        } else {
            byte mac[6];
            parseBytes(devMac.c_str(), ':', mac, 6, 16);
#ifdef USE_BLE
            NimBLEAddress addr = NimBLEAddress(mac, 0);

            if (!stopConnect && addr) {
                Serial.printf("connecting to %s\n", addr.toString().c_str());
                const unsigned long connectStart = millis();
                if (serialBLE.connect(addr)) {
                    connectedBTAddress = addr.toString();
                    phase1Connected = true;
                }
                logWatchdog("obd", "ble_transport_connect", millis() - connectStart, 3000);
            }
#else
            BTAddress addr = mac;
            int channel = 0;

            const unsigned long channelsStart = millis();
            std::map<int, std::string> channels = serialBt.getChannels(addr);
            logWatchdog("obd", "bt_get_channels", millis() - channelsStart, 3000);
            Serial.printf("scanned for services, found %d\n", channels.size());
            for (auto const &entry: channels) {
                Serial.printf("     channel %d (%s)\n", entry.first, entry.second.c_str());
            }

            if (!channels.empty()) {
                channel = channels.begin()->first;
            }

            if (!stopConnect && addr) {
                Serial.printf("connecting to %s - %d\n", addr.toString().c_str(), channel);
                const unsigned long connectStart = millis();
                if (serialBt.connect(addr, channel, ESP_SPP_SEC_NONE, ESP_SPP_ROLE_SLAVE)) {
                    connectedBTAddress = addr.toString().c_str();
                    phase1Connected = true;
                }
                logWatchdog("obd", "bt_transport_connect", millis() - connectStart, 3000);
            }
#endif
        }

        if (!stopConnect && !phase1Connected) {
            Serial.println("Couldn't connect to OBD scanner - Phase 1");
            logEvent("warn", "obd", "connect_phase1_failed", "transport_connect_failed");
        }

#ifdef USE_BLE
        if (!stopConnect && !serialBLE.isClosed() && serialBLE.connected()) {
            int retryCount = 0;
            while (!elm327.begin(serialBLE, debug, 2000, protocol) && retryCount < 3 && !stopConnect) {
                Serial.println("Couldn't connect to OBD scanner - Phase 2");
                logEvent("warn", "obd", "connect_phase2_retry", "elm327_begin_failed", retryCount + 1);
                delay(BT_DISCOVER_TIME);
                retryCount++;
            }
        }
#else
        if (!stopConnect && !serialBt.isClosed() && serialBt.connected()) {
            int retryCount = 0;
            while (!elm327.begin(serialBt, debug, 2000, protocol) && retryCount < 3 && !stopConnect) {
                Serial.println("Couldn't connect to OBD scanner - Phase 2");
                logEvent("warn", "obd", "connect_phase2_retry", "elm327_begin_failed", retryCount + 1);
                delay(BT_DISCOVER_TIME);
                retryCount++;
            }
        }
#endif

        if (stopConnect) {
            return;
        }

        if (elm327.connected) {
            Serial.println("Connected to ELM327");

            if (connectedCallback) {
                connectedCallback();
            }

            if (!reconnect) {
                if (protocol == AUTOMATIC &&
                    elm327.sendCommand_Blocking("AT DP") == ELM_SUCCESS &&
                    strlen(elm327.payload) > 0) {
                    auto protocol = String(elm327.payload);
                    protocol.replace("AUTO", "");
                    Serial.printf("ELM327 protocol: %s\n", protocol.c_str());
                }
                setCheckPidSupport(this->checkPidSupport);
                elm327.specifyNumResponses = this->specifyNumResponses;
                initDone = true;
            }
            return;
        }

        delay(BT_DISCOVER_TIME);
        Serial.println("Restarting OBD connect.");
        logTransition("obd", "connecting", "reconnecting", "connect_retry");
        resetTransport();
        if (connectErrorCallback) {
            connectErrorCallback();
        }
        reconnect = true;
    }
}

void OBDClass::loop() {
    if (!stopConnect && reconnectPending) {
        if (static_cast<long>(millis() - reconnectAt) >= 0) {
            Serial.println("Restarting OBD connect.");
            connect(true);
        }
        delay(100);
        return;
    }

#ifdef USE_BLE
    if (!stopConnect && serialBLE && !serialBLE.isClosed()) {
#else
    if (!stopConnect && serialBt && !serialBt.isClosed()) {
#endif
        if (queryPending) {
            executeQuery();
            return;
        }

#ifdef DEBUG_OBDSTATE
        OBDState *state = nextState();
        if (state != nullptr && state->getType() == obd::READ && state->getLastUpdate() != -1 && state->isSupported()) {
            if (state->valueType() == OBD_STATE_TYPE_INT) {
                auto s = reinterpret_cast<TypedOBDState<int> *>(state);
                Serial.printf("%s : %d -> %d\n", s->getName(), s->getOldValue(), s->getValue());
            }
            if (state->valueType() == OBD_STATE_TYPE_FLOAT) {
                auto s = reinterpret_cast<TypedOBDState<float> *>(state);
                Serial.printf("%s : %4.2f -> %4.2f\n", s->getName(), s->getOldValue(), s->getValue());
            }
            if (state->valueType() == OBD_STATE_TYPE_BOOL) {
                auto s = reinterpret_cast<TypedOBDState<bool> *>(state);
                Serial.printf("%s %d -> %d\n", s->getName(), s->getOldValue(), s->getValue());
            }
        }
#else
        nextState();
#endif
    } else {
        delay(500);
    }
}

void OBDClass::onConnected(const std::function<void()> &callback) {
    connectedCallback = callback;
}

void OBDClass::onConnectError(const std::function<void()> &callback) {
    connectErrorCallback = callback;
}

DTCs *OBDClass::getDTCs() {
    return dtcsRead ? &dtcs : nullptr;
}

bool OBDClass::resetDTCs() {
    return elm327.resetDTC();
}

#ifdef USE_BLE
void OBDClass::onDevicesDiscovered(const std::function<void(BLEScanResultsSet * scanResult)> &callable) {
    devDiscoveredCallback = callable;
}
#else
void OBDClass::onDevicesDiscovered(const std::function<void(BTScanResults *scanResult)> &callable) {
    devDiscoveredCallback = callable;
}
#endif

std::string OBDClass::getConnectedBTAddress() const {
    return connectedBTAddress;
}

uint16_t OBDClass::getPayloadLength() const {
    return elm327.PAYLOAD_LEN;
}

void OBDClass::executeQuery() {
    OBDQueryResult result = {};

    if (pendingQuery.mode == OBDQuery::RAW_COMMAND) {
        int8_t status = elm327.sendCommand_Blocking(pendingQuery.command);
        result.status = status;
        result.success = (status == ELM_SUCCESS);
        if (elm327.payload != nullptr) {
            strncpy(result.payload, elm327.payload, QUERY_MAX_PAYLOAD - 1);
            result.payload[QUERY_MAX_PAYLOAD - 1] = '\0';
        }
    } else {
        if (pendingQuery.header > 0) {
            char command[20] = {'\0'};
            char h[10] = {'\0'};
            snprintf(h, sizeof(h), "%X", pendingQuery.header);
            snprintf(command, sizeof(command), "AT SH %s", h);
            elm327.sendCommand_Blocking(command);
        }

        double value = elm327.processPID(
            pendingQuery.service, pendingQuery.pid,
            pendingQuery.numResponses, pendingQuery.numExpectedBytes,
            1, 0
        );
        result.status = elm327.nb_rx_state;
        result.success = (elm327.nb_rx_state == ELM_SUCCESS);
        result.value = value;
        if (elm327.payload != nullptr) {
            strncpy(result.payload, elm327.payload, QUERY_MAX_PAYLOAD - 1);
            result.payload[QUERY_MAX_PAYLOAD - 1] = '\0';
        }

        if (pendingQuery.header > 0) {
            elm327.sendCommand_Blocking("AT D");
        }
    }

    queryResult = result;
    queryPending = false;
    queryDone = true;
}

bool OBDClass::submitQuery(const OBDQuery &query) {
    if (queryPending || !elm327.connected) {
        return false;
    }
    queryDone = false;
    pendingQuery = query;
    queryPending = true;
    return true;
}

bool OBDClass::isQueryDone() const {
    return queryDone;
}

OBDQueryResult OBDClass::getQueryResult() {
    queryDone = false;
    return queryResult;
}

OBDClass OBD;
