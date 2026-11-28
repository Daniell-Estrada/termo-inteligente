#include "thermo_controller.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "sound.h"
#include "text.h"

namespace thermo {

namespace {
constexpr const char* UNKNOWN_USER = "?";
}

ThermoController::ThermoController(ThermoSettings& settings, TemperatureProfile profile,
                                   const CardAuthorizer& authorizer, EventSink& events)
    : settings_(settings),
      profile_(profile),
      authorizer_(authorizer),
      events_(events),
      fan_(settings.temperature),
      alarms_(settings.temperature, settings.alarm, events),
      lock_(settings.access, events),
      upper_{OccupancyEstimator(settings.occupancy, Compartment::Upper), std::nullopt, false, std::nullopt},
      lower_{OccupancyEstimator(settings.occupancy, Compartment::Lower), std::nullopt, false, std::nullopt},
      capacity_(settings.occupancy),
      lid_(settings.access.lidDebounceMs),
      stats_(settings.temperature) {
  restoreProfile(profile);
}

void ThermoController::restoreProfile(TemperatureProfile profile) {
  profile_ = profile;
  settings_.temperature = settingsFor(profile);
}

void ThermoController::useProfile(TemperatureProfile profile, const char* source, uint32_t nowMs) {
  profile_ = profile;
  settings_.temperature = settingsFor(profile);
  alarms_.restartPreCooling(nowMs);
  stats_.reset();
  if (insideC_) stats_.add(*insideC_, nowMs);
  char detail[EVENT_DETAIL_SIZE];
  std::snprintf(detail, sizeof(detail), "%s %.20s", profileCode(profile), source);
  events_.publish(makeEvent(EventType::ProfileChanged, detail));
  refreshState(nowMs);
}

void ThermoController::start(bool lidOpenRaw, uint32_t nowMs) {
  lid_.reset(lidOpenRaw, nowMs);
  lock_.assumeLid(lidOpenRaw, nowMs);
  wasLidOpen_ = lidOpenRaw;
  events_.publish(makeEvent(EventType::SystemStarted));
  refreshState(nowMs);
}

void ThermoController::onInsideTemperature(std::optional<float> insideC, uint32_t nowMs) {
  insideSensorFault_ = !insideC.has_value();
  if (!insideC) return;
  insideC_ = insideC;
  stats_.add(*insideC, nowMs);
}

void ThermoController::onAmbient(std::optional<float> temperatureC, std::optional<float> humidityPct) {
  ambient_.update(temperatureC, humidityPct);
}

ThermoController::CompartmentTracker& ThermoController::tracker(Compartment compartment) {
  return compartment == Compartment::Upper ? upper_ : lower_;
}

int ThermoController::overallOccupancyPct() const {
  int total = 0;
  int measured = 0;
  for (const CompartmentTracker* compartment : {&upper_, &lower_}) {
    if (const std::optional<int> percent = compartment->stablePct) {
      total += *percent;
      ++measured;
    }
  }
  return measured == 0 ? 0 : total / measured;
}

void ThermoController::onDistance(Compartment compartment, std::optional<float> distanceCm, uint32_t nowMs) {
  if (!distanceCm || lock_.lidOpen()) return;
  CompartmentTracker& current = tracker(compartment);
  current.estimator.update(*distanceCm);
  if (!current.estimator.windowFull()) return;
  current.stablePct = current.estimator.percent();
  const bool settled = lidClosedAtMs_ && nowMs - *lidClosedAtMs_ >= settings_.occupancy.itemSettleMs;
  if (current.settlePending && settled) {
    if (current.beforeOpenPct) reportItemChange(compartment, *current.beforeOpenPct, *current.estimator.percent());
    current.settlePending = false;
    current.beforeOpenPct.reset();
  }
  const int overall = overallOccupancyPct();
  const CapacityChange change = capacity_.update(overall);
  if (change == CapacityChange::None) return;
  char detail[EVENT_DETAIL_SIZE];
  std::snprintf(detail, sizeof(detail), "%d%%", overall);
  events_.publish(makeEvent(change == CapacityChange::BecameHigh ? EventType::CapacityHigh : EventType::CapacityNormal,
                            detail));
}

void ThermoController::reportItemChange(Compartment compartment, int previousPct, int currentPct) {
  const int delta = currentPct - previousPct;
  if (std::abs(delta) < settings_.occupancy.itemChangeMinPercent) return;
  char detail[EVENT_DETAIL_SIZE];
  std::snprintf(detail, sizeof(detail), "%.16s %+d%% %s", openedBy_, std::clamp(delta, -100, 100),
                compartmentCode(compartment));
  events_.publish(makeEvent(delta > 0 ? EventType::ItemAdded : EventType::ItemRemoved, detail));
}

void ThermoController::onCard(const char* uid, uint32_t nowMs) {
  const bool repeated = std::strcmp(uid, lastCardUid_) == 0 && lastCardAtMs_ &&
                        nowMs - *lastCardAtMs_ <= settings_.access.repeatedCardIgnoreMs;
  copyText(lastCardUid_, sizeof(lastCardUid_), uid);
  lastCardAtMs_ = nowMs;
  if (repeated) return;
  if (const char* holder = authorizer_.holderOf(uid)) {
    if (lock_.lockBy(holder)) return;
    lock_.unlock(holder, nowMs);
    events_.publish(makeEvent(EventType::AccessGranted, holder));
    return;
  }
  events_.publish(makeEvent(EventType::AccessDenied, uid));
}

void ThermoController::onCommand(const Command& command, uint32_t nowMs) {
  switch (command.type) {
    case CommandType::Unlock:
      lock_.unlock(command.source, nowMs);
      events_.publish(makeEvent(EventType::RemoteUnlock, command.source));
      return;
    case CommandType::Silence:
      alarms_.silence(nowMs);
      events_.publish(makeEvent(EventType::BuzzerSilenced, command.source));
      return;
    case CommandType::UseColdChain:
      useProfile(TemperatureProfile::ColdChain, command.source, nowMs);
      return;
    case CommandType::UseControlledRoom:
      useProfile(TemperatureProfile::ControlledRoom, command.source, nowMs);
      return;
  }
}

void ThermoController::trackLidTransitions(uint32_t nowMs) {
  const bool open = lock_.lidOpen();
  if (open && !wasLidOpen_) {
    for (CompartmentTracker* compartment : {&upper_, &lower_}) {
      if (!compartment->settlePending || !compartment->beforeOpenPct) {
        compartment->beforeOpenPct = compartment->stablePct;
      }
      compartment->settlePending = false;
    }
    copyText(openedBy_, sizeof(openedBy_), lock_.openedWithoutPermission() ? UNKNOWN_USER : lock_.lastUser());
    lidClosedAtMs_.reset();
  } else if (!open && wasLidOpen_) {
    lidClosedAtMs_ = nowMs;
    for (CompartmentTracker* compartment : {&upper_, &lower_}) {
      compartment->estimator.resetFilter();
      compartment->settlePending = true;
    }
  }
  wasLidOpen_ = open;
}

void ThermoController::update(bool lidOpenRaw, uint32_t nowMs) {
  lock_.updateLid(lid_.update(lidOpenRaw, nowMs), nowMs);
  trackLidTransitions(nowMs);
  const std::optional<float> inside = insideSensorFault_ ? std::nullopt : insideC_;
  const std::optional<AmbientReading> ambient = ambient_.current();
  const std::optional<float> ambientC = ambient ? std::optional<float>(ambient->temperatureC) : std::nullopt;
  fan_.update(inside, ambientC);
  alarms_.update(AlarmInputs{inside, insideSensorFault_, lock_.lidOpen(), lock_.openedWithoutPermission(),
                             lock_.lidOpenForMs(nowMs), ambientC},
                 nowMs);
  refreshState(nowMs);
}

uint16_t ThermoController::soundAt(uint32_t nowMs) const {
  if (alarms_.active()) return alarms_.silenced(nowMs) ? 0 : alarmPatternHz(alarms_.reason(), nowMs);
  if (!lock_.lidOpen()) return 0;
  return doorReminderHz(lock_.lidOpenForMs(nowMs), settings_.alarm.doorReminderAfterMs,
                        settings_.alarm.doorReminderEveryMs);
}

void ThermoController::refreshState(uint32_t nowMs) {
  state_.insideC = insideC_;
  state_.insideSensorFault = insideSensorFault_;
  state_.ambient = ambient_.current();
  state_.dewPointC =
      state_.ambient ? dewPointC(state_.ambient->temperatureC, state_.ambient->humidityPct) : std::nullopt;
  state_.distanceCm = upper_.estimator.distanceCm();
  state_.lowerDistanceCm = lower_.estimator.distanceCm();
  state_.upperOccupancyPct = upper_.stablePct;
  state_.lowerOccupancyPct = lower_.stablePct;
  state_.occupancyPct = overallOccupancyPct();
  state_.lidOpen = lock_.lidOpen();
  state_.lidOpenForMs = lock_.lidOpenForMs(nowMs);
  state_.fanOn = fan_.demand() && !lock_.lidOpen();
  state_.locked = lock_.locked();
  state_.alarmReason = alarms_.reason();
  state_.preCooling = alarms_.preCooling();
  state_.buzzerSilenced = alarms_.silenced(nowMs);
  state_.buzzerToneHz = soundAt(nowMs);
  state_.unlockRemainingMs = lock_.unlockRemainingMs(nowMs);
  copyText(state_.lastUser, sizeof(state_.lastUser), lock_.lastUser());
  state_.uptimeS = nowMs / 1000;
  state_.temperature = stats_.summary();
  state_.profile = profile_;
  state_.safeMinC = settings_.temperature.safeMinC;
  state_.safeMaxC = settings_.temperature.safeMaxC;
}

}
