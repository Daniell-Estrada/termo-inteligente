#include "command_sources.h"

#include <cstdio>

#include "clock.h"
#include "command_parser.h"
#include "config.h"
#include "text.h"
#include "ui/labels.h"
#include "ui/strings_es.h"
#include "ui/telegram_messages.h"

namespace net {

namespace {
constexpr const char* APP_SOURCE_FORMAT = "App/%s";
constexpr const char* PENDING_COMMANDS_QUERY = "orderBy=%22%24key%22&limitToFirst=4";

String withoutBotSuffix(String text) {
  text.trim();
  const int mention = text.indexOf('@');
  return mention > 0 ? text.substring(0, mention) : text;
}
}

TelegramChannel::TelegramChannel(const char* token, const char* chatId, SharedState& state, LogQueue& log)
    : chatId_(chatId),
      state_(state),
      log_(log),
      enabled_(token != nullptr && *token != '\0'),
      bot_(token != nullptr ? token : "", client_) {}

void TelegramChannel::begin() { client_.setCACert(TELEGRAM_CERTIFICATE_ROOT); }

bool TelegramChannel::enabled() const { return enabled_; }

void TelegramChannel::notify(const char* text) {
  if (enabled_) bot_.sendMessage(chatId_, text, "");
}

void TelegramChannel::announceOnlineOnce() {
  if (!enabled_ || announced_) return;
  announced_ = bot_.sendMessage(chatId_, ui::es::telegram::ONLINE, "");
}

bool TelegramChannel::handle(const telegramMessage& message, thermo::Command& command) {
  namespace t = ui::es::telegram;
  if (message.chat_id != chatId_) {
    char reply[96];
    std::snprintf(reply, sizeof(reply), t::UNAUTHORIZED_FORMAT, message.chat_id.c_str());
    bot_.sendMessage(message.chat_id, reply, "");
    log_.printf("telegram: rejected chat %s", message.chat_id.c_str());
    return false;
  }
  const String text = withoutBotSuffix(message.text);
  const std::optional<uint64_t> sentAtMs =
      message.date.length() > 0 ? std::optional<uint64_t>(strtoull(message.date.c_str(), nullptr, 10) * 1000ULL)
                                : std::nullopt;
  const bool changesState = text == t::COMMAND_UNLOCK || text == t::COMMAND_SILENCE ||
                            text == t::COMMAND_COLD_CHAIN || text == t::COMMAND_CONTROLLED_ROOM;
  if (changesState && !thermo::isFreshCommand(sentAtMs, epochNowMs(), config::COMMAND_MAX_AGE_MS)) {
    bot_.sendMessage(chatId_, t::STALE_COMMAND_REPLY, "");
    log_.printf("telegram: stale command %s ignored", text.c_str());
    return false;
  }
  if (text == t::COMMAND_STATUS) {
    char status[ui::TELEGRAM_MESSAGE_SIZE];
    ui::telegramStatus(state_.load(), status, sizeof(status));
    bot_.sendMessage(chatId_, status, "");
    return false;
  }
  if (text == t::COMMAND_UNLOCK) {
    command = thermo::makeCommand(thermo::CommandType::Unlock, t::SOURCE_NAME);
    bot_.sendMessage(chatId_, t::UNLOCK_REPLY, "");
    return true;
  }
  if (text == t::COMMAND_SILENCE) {
    command = thermo::makeCommand(thermo::CommandType::Silence, t::SOURCE_NAME);
    bot_.sendMessage(chatId_, t::SILENCE_REPLY, "");
    return true;
  }
  const std::optional<thermo::TemperatureProfile> profile =
      text == t::COMMAND_COLD_CHAIN        ? std::optional(thermo::TemperatureProfile::ColdChain)
      : text == t::COMMAND_CONTROLLED_ROOM ? std::optional(thermo::TemperatureProfile::ControlledRoom)
                                           : std::nullopt;
  if (profile) {
    const bool coldChain = *profile == thermo::TemperatureProfile::ColdChain;
    command = thermo::makeCommand(coldChain ? thermo::CommandType::UseColdChain : thermo::CommandType::UseControlledRoom,
                                  t::SOURCE_NAME);
    char reply[96];
    std::snprintf(reply, sizeof(reply), t::PROFILE_REPLY_FORMAT, ui::profileTelegramLabel(*profile));
    bot_.sendMessage(chatId_, reply, "");
    return true;
  }
  bot_.sendMessage(chatId_, t::HELP, "");
  return false;
}

size_t TelegramChannel::poll(thermo::Command* output, size_t capacity) {
  size_t count = 0;
  int received = bot_.getUpdates(bot_.last_message_received + 1);
  while (received > 0) {
    for (int i = 0; i < received; ++i) {
      thermo::Command command;
      if (handle(bot_.messages[i], command) && count < capacity) output[count++] = command;
    }
    received = bot_.getUpdates(bot_.last_message_received + 1);
  }
  return count;
}

AppCommandChannel::AppCommandChannel(FirebaseClient& firebase, LogQueue& log) : firebase_(firebase), log_(log) {}

bool AppCommandChannel::enabled() const { return firebase_.configured(); }

size_t AppCommandChannel::poll(thermo::Command* output, size_t capacity) {
  if (!epochNowMs()) return 0;
  String body;
  if (!firebase_.get(thermo::paths::COMMANDS, PENDING_COMMANDS_QUERY, body)) return 0;
  thermo::PendingCommand pending[thermo::MAX_PENDING_COMMANDS];
  const size_t found = thermo::parsePendingCommands(body.c_str(), pending, thermo::MAX_PENDING_COMMANDS);
  size_t count = 0;
  for (size_t i = 0; i < found; ++i) {
    char path[sizeof(thermo::paths::COMMANDS) + thermo::COMMAND_ID_SIZE + 1];
    std::snprintf(path, sizeof(path), "%s/%.*s", thermo::paths::COMMANDS, static_cast<int>(thermo::COMMAND_ID_SIZE - 1),
                  pending[i].id);
    firebase_.remove(path);
    if (!thermo::isFreshCommand(pending[i].issuedAtMs, epochNowMs(), config::COMMAND_MAX_AGE_MS)) {
      log_.printf("app command %s discarded: older than %lu s", pending[i].id,
                  static_cast<unsigned long>(config::COMMAND_MAX_AGE_MS / 1000));
      continue;
    }
    if (!pending[i].command) {
      log_.printf("app command %s discarded: invalid payload", pending[i].id);
      continue;
    }
    if (count >= capacity) continue;
    char source[thermo::COMMAND_SOURCE_SIZE];
    std::snprintf(source, sizeof(source), APP_SOURCE_FORMAT, pending[i].command->source);
    output[count++] = thermo::makeCommand(pending[i].command->type, source);
  }
  return count;
}

}
