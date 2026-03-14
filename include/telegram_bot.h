#pragma once

#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include "config.h"
#include "pump_control.h"

static WiFiClientSecure secureClient;
static UniversalTelegramBot bot(TELEGRAM_BOT_TOKEN, secureClient);

static int* tgThresholdPtr = nullptr;
static int* tgMoisturePtr = nullptr;
static bool tgEnabled = false;

void tgSetPointers(int* thresholdPtr, int* moisturePtr) {
    tgThresholdPtr = thresholdPtr;
    tgMoisturePtr = moisturePtr;
}

void initTelegram() {
    secureClient.setInsecure();

    if (String(TELEGRAM_BOT_TOKEN) == "YOUR_BOT_TOKEN") {
        Serial.println("Telegram: Bot token not configured, skipping");
        tgEnabled = false;
        return;
    }

    tgEnabled = true;
    Serial.println("Telegram bot initialized");
}

void sendTelegramAlert(const String& message) {
    if (!tgEnabled) return;
    bot.sendMessage(TELEGRAM_CHAT_ID, message, "");
    Serial.println("Telegram alert sent");
}

void sendBootMessage() {
    if (!tgEnabled) return;
    String msg = "🌱 *Watering System Online*\n";
    msg += "IP: " + WiFi.localIP().toString() + "\n";
    msg += "Threshold: " + String(tgThresholdPtr ? *tgThresholdPtr : DEFAULT_THRESHOLD) + "%\n";
    msg += "Dashboard: http://" + WiFi.localIP().toString();
    bot.sendMessage(TELEGRAM_CHAT_ID, msg, "Markdown");
}

void sendPumpAlert(int moisture) {
    if (!tgEnabled) return;
    String msg = "💧 *Pump Activated*\n";
    msg += "Moisture: " + String(moisture) + "%\n";
    msg += "Threshold: " + String(tgThresholdPtr ? *tgThresholdPtr : DEFAULT_THRESHOLD) + "%\n";
    msg += "Duration: " + String(getPumpDuration() / 1000.0, 1) + "s";
    bot.sendMessage(TELEGRAM_CHAT_ID, msg, "Markdown");
}

void sendCriticalAlert(int moisture) {
    if (!tgEnabled) return;
    String msg = "🚨 *CRITICAL: Moisture Very Low*\n";
    msg += "Moisture: " + String(moisture) + "%\n";
    msg += "Pump ran recently but soil is still dry!";
    bot.sendMessage(TELEGRAM_CHAT_ID, msg, "Markdown");
}

void handleTelegramMessages() {
    if (!tgEnabled) return;

    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);

    while (numNewMessages) {
        for (int i = 0; i < numNewMessages; i++) {
            String chatId = String(bot.messages[i].chat_id);
            String text = bot.messages[i].text;

            if (chatId != String(TELEGRAM_CHAT_ID)) continue;

            if (text == "/status") {
                String msg = "📊 *System Status*\n";
                msg += "Moisture: " + String(tgMoisturePtr ? *tgMoisturePtr : 0) + "%\n";
                msg += "Pump: " + String(isPumpRunning() ? "Running" : "Idle") + "\n";
                msg += "Threshold: " + String(tgThresholdPtr ? *tgThresholdPtr : DEFAULT_THRESHOLD) + "%\n";
                msg += "Last Pump: " + String(getSecondsSinceLastPump()) + "s ago\n";
                msg += "Uptime: " + String(millis() / 60000) + " min\n";
                msg += "WiFi: " + String(WiFi.RSSI()) + " dBm";
                bot.sendMessage(chatId, msg, "Markdown");
            }
            else if (text == "/pump") {
                if (!isPumpRunning()) {
                    startPump();
                    bot.sendMessage(chatId, "💧 Pump started manually", "");
                } else {
                    bot.sendMessage(chatId, "⚠️ Pump is already running", "");
                }
            }
            else if (text.startsWith("/setthreshold")) {
                int spaceIdx = text.indexOf(' ');
                if (spaceIdx > 0) {
                    int val = text.substring(spaceIdx + 1).toInt();
                    if (val >= 0 && val <= 100 && tgThresholdPtr) {
                        *tgThresholdPtr = val;
                        bot.sendMessage(chatId, "✅ Threshold set to " + String(val) + "%", "");
                    } else {
                        bot.sendMessage(chatId, "❌ Invalid value (0-100)", "");
                    }
                } else {
                    bot.sendMessage(chatId, "Usage: /setthreshold 30", "");
                }
            }
            else if (text == "/help") {
                String msg = "🤖 *Available Commands*\n\n";
                msg += "/status - Current system status\n";
                msg += "/pump - Manually trigger pump\n";
                msg += "/setthreshold N - Set threshold (0-100)\n";
                msg += "/help - Show this message";
                bot.sendMessage(chatId, msg, "Markdown");
            }
            else {
                bot.sendMessage(chatId, "Unknown command. Send /help for options.", "");
            }
        }
        numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
}
