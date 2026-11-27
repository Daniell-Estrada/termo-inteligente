#include "thermo_controller.h"

#include <cstdio>
#include <cstring>

#include "text.h"

namespace thermo {

ThermoController::ThermoController(const ThermoSettings& settings, const CardAuthorizer& authorizer, EventSink& events)
    : settings_(settings),
      authorizer_(authorizer),
      events_(events),
      fan_(settings.temperature),
      alarms_(settings.temperature, settings.alarm, events),
      lock_(settings.access, events),
      occupancy_(settings.occupancy),
      lid_(settings.access.lidDebounceMs) {}

void ThermoController::start(bool lidOpenRaw, uint32_t nowMs) {
  lid_.reset(lidOpenRaw, nowMs);
  lock_.assumeLid(lidOpenRaw, nowMs);
  events_.publish(makeEvent(EventType::SystemStarted));
  refreshState(nowMs);
}

void ThermoController::onInsideTemperature(std::optional<float> insideC) {
  insideSensorFault_ = !insideC.has_value();
  if (insideC) insideC_ = insideC;
}

void ThermoController::onAmbient(std::optional<float> temperatureC, std::optional<float> humidityPct) {
  ambient_.update(temperatureC, humidityPct);
}

void ThermoController::onDistance(std::optional<float> distanceCm) {
  if (!distanceCm || lock_.lidOpen()) return;
  const CapacityChange change = occupancy_.update(*distanceCm);
  if (change == CapacityChange::None) return;
  char detail[EVENT_DETAIL_SIZE];
  std::snprintf(detail, sizeof(detail), "%d%%", occupancy_.percent());
  events_.publish(makeEvent(change == CapacityChange::BecameHigh ? EventType::CapacityHigh : EventType::CapacityNormal,
                            detail));
}

void ThermoController::onCard(const char* uid, uint32_t nowMs) {
  const bool repeated = std::strcmp(uid, lastCardUid_) == 0 && lastCardAtMs_ &&
                        nowMs - *lastCardAtMs_ <= settings_.access.repeatedCardIgnoreMs;
  copyText(lastCardUid_, sizeof(lastCardUid_), uid);
  lastCardAtMs_ = nowMs;
  if (repeated) return;
  if (const char* holder = authorizer_.holderOf(uid)) {
    grantAccess(holder, nowMs);
    return;
  }
  cardDeniedAtMs_ = nowMs;
  events_.publish(makeEvent(EventType::AccessDenied, uid));
}

void ThermoController::grantAccess(const char* holder, uint32_t nowMs) {
  lock_.unlock(holder, nowMs);
  events_.publish(makeEvent(EventType::AccessGranted, holder));
}

void ThermoController::onCommand(const Command& command, uint32_t nowMs) {
  if (command.type == CommandType::Unlock) {
    lock_.unlock(command.source, nowMs);
    events_.publish(makeEvent(EventType::RemoteUnlock, command.source));
    return;
  }
  alarms_.silence(nowMs);
  events_.publish(makeEvent(EventType::BuzzerSilenced, command.source));
}

void ThermoController::update(bool lidOpenRaw, uint32_t nowMs) {
  lock_.updateLid(lid_.update(lidOpenRaw, nowMs), nowMs);
  const std::optional<float> inside = insideSensorFault_ ? std::nullopt : insideC_;
  const std::optional<AmbientReading> ambient = ambient_.current();
  const std::optional<float> ambientC = ambient ? std::optional<float>(ambient->temperatureC) : std::nullopt;
  fan_.update(inside, ambientC);
  alarms_.update(AlarmInputs{inside, insideSensorFault_, lock_.lidOpen(), lock_.openedWithoutPermission(),
                             lock_.lidOpenForMs(nowMs)},
                 nowMs);
  refreshState(nowMs);
}

void ThermoController::refreshState(uint32_t nowMs) {
  state_.insideC = insideC_;
  state_.insideSensorFault = insideSensorFault_;
  state_.ambient = ambient_.current();
  state_.distanceCm = occupancy_.distanceCm();
  state_.occupancyPct = occupancy_.percent();
  state_.lidOpen = lock_.lidOpen();
  state_.fanOn = fan_.demand() && !lock_.lidOpen();
  state_.locked = lock_.locked();
  state_.alarmReason = alarms_.reason();
  state_.preCooling = alarms_.preCooling();
  state_.buzzerSilenced = alarms_.silenced(nowMs);
  const std::optional<uint32_t> sinceDenied =
      cardDeniedAtMs_ ? std::optional<uint32_t>(nowMs - *cardDeniedAtMs_) : std::nullopt;
  state_.buzzerToneHz = buzzerToneHz(alarms_.active(), state_.buzzerSilenced, sinceDenied, nowMs, settings_.alarm);
  state_.unlockRemainingMs = lock_.unlockRemainingMs(nowMs);
  copyText(state_.lastUser, sizeof(state_.lastUser), lock_.lastUser());
  state_.uptimeS = nowMs / 1000;
}

}
