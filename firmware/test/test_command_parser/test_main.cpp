#include <unity.h>

#include "command_parser.h"

using thermo::CommandType;
using thermo::PendingCommand;

void setUp() {}
void tearDown() {}

void test_parses_valid_commands_in_order() {
  const char* json =
      "{\"-Nab1\":{\"type\":\"UNLOCK\",\"by\":\"Daniel\",\"uid\":\"u1\",\"ts\":1},"
      "\"-Nab2\":{\"type\":\"SILENCE\",\"by\":\"Camilo\",\"uid\":\"u2\",\"ts\":2}}";
  PendingCommand pending[thermo::MAX_PENDING_COMMANDS];
  TEST_ASSERT_EQUAL(2, thermo::parsePendingCommands(json, pending, thermo::MAX_PENDING_COMMANDS));
  TEST_ASSERT_EQUAL_STRING("-Nab1", pending[0].id);
  TEST_ASSERT_TRUE(pending[0].command.has_value());
  TEST_ASSERT_EQUAL(CommandType::Unlock, pending[0].command->type);
  TEST_ASSERT_EQUAL_STRING("Daniel", pending[0].command->source);
  TEST_ASSERT_EQUAL(CommandType::Silence, pending[1].command->type);
}

void test_parses_profile_commands() {
  const char* json = "{\"a\":{\"type\":\"USE_COLD_CHAIN\",\"by\":\"x\"},\"b\":{\"type\":\"USE_CONTROLLED_ROOM\",\"by\":\"x\"}}";
  PendingCommand pending[thermo::MAX_PENDING_COMMANDS];
  TEST_ASSERT_EQUAL(2, thermo::parsePendingCommands(json, pending, thermo::MAX_PENDING_COMMANDS));
  TEST_ASSERT_EQUAL(CommandType::UseColdChain, pending[0].command->type);
  TEST_ASSERT_EQUAL(CommandType::UseControlledRoom, pending[1].command->type);
  TEST_ASSERT_EQUAL_STRING("USE_CONTROLLED_ROOM", thermo::commandTypeCode(CommandType::UseControlledRoom));
}

void test_parses_custom_profile_command() {
  const char* json =
      "{\"a\":{\"type\":\"USE_PROFILE\",\"by\":\"Ana\",\"profile\":{\"id\":\"p7k2\",\"name\":\"Insulina\",\"min\":2,"
      "\"max\":8.5}},\"b\":{\"type\":\"USE_PROFILE\",\"by\":\"Ana\",\"profile\":{\"id\":\"bad id\",\"name\":\"X\","
      "\"min\":2,\"max\":3}},\"c\":{\"type\":\"USE_PROFILE\",\"by\":\"Ana\",\"profile\":{\"id\":\"p1\",\"name\":\"X\","
      "\"min\":5,\"max\":6}}}";
  PendingCommand pending[thermo::MAX_PENDING_COMMANDS];
  TEST_ASSERT_EQUAL(3, thermo::parsePendingCommands(json, pending, thermo::MAX_PENDING_COMMANDS));
  TEST_ASSERT_TRUE(pending[0].command.has_value());
  TEST_ASSERT_EQUAL(CommandType::UseProfile, pending[0].command->type);
  TEST_ASSERT_EQUAL_STRING("p7k2", pending[0].command->profile.id);
  TEST_ASSERT_EQUAL_STRING("Insulina", pending[0].command->profile.name);
  TEST_ASSERT_EQUAL_FLOAT(8.5f, pending[0].command->profile.maxC);
  TEST_ASSERT_FALSE(pending[1].command.has_value());
  TEST_ASSERT_FALSE(pending[2].command.has_value());
}

void test_parses_new_control_commands() {
  const char* json =
      "{\"a\":{\"type\":\"LOCK\",\"by\":\"x\"},\"b\":{\"type\":\"FAN_OFF\",\"by\":\"x\"},"
      "\"c\":{\"type\":\"RESET_STATS\",\"by\":\"x\"},\"d\":{\"type\":\"SELF_TEST\",\"by\":\"x\"}}";
  PendingCommand pending[thermo::MAX_PENDING_COMMANDS];
  TEST_ASSERT_EQUAL(4, thermo::parsePendingCommands(json, pending, thermo::MAX_PENDING_COMMANDS));
  TEST_ASSERT_EQUAL(CommandType::Lock, pending[0].command->type);
  TEST_ASSERT_EQUAL(CommandType::FanOff, pending[1].command->type);
  TEST_ASSERT_EQUAL(CommandType::ResetStats, pending[2].command->type);
  TEST_ASSERT_EQUAL(CommandType::RunSelfTest, pending[3].command->type);
}

void test_reads_server_timestamp() {
  const char* json = "{\"a\":{\"type\":\"UNLOCK\",\"by\":\"x\",\"ts\":1795841581000}}";
  PendingCommand pending[thermo::MAX_PENDING_COMMANDS];
  thermo::parsePendingCommands(json, pending, thermo::MAX_PENDING_COMMANDS);
  TEST_ASSERT_TRUE(pending[0].issuedAtMs.has_value());
  TEST_ASSERT_TRUE(*pending[0].issuedAtMs == 1795841581000ULL);
}

void test_only_recent_commands_are_fresh() {
  const uint64_t now = 1795841581000ULL;
  TEST_ASSERT_TRUE(thermo::isFreshCommand(now - 5000, now, 60000));
  TEST_ASSERT_TRUE(thermo::isFreshCommand(now + 2000, now, 60000));
  TEST_ASSERT_FALSE(thermo::isFreshCommand(now - 20 * 60000ULL, now, 60000));
  TEST_ASSERT_FALSE(thermo::isFreshCommand(std::nullopt, now, 60000));
  TEST_ASSERT_FALSE(thermo::isFreshCommand(now, std::nullopt, 60000));
}

void test_invalid_command_keeps_id_for_cleanup() {
  const char* json = "{\"-Bad\":{\"type\":\"FORMAT_DISK\",\"by\":\"x\"}}";
  PendingCommand pending[thermo::MAX_PENDING_COMMANDS];
  TEST_ASSERT_EQUAL(1, thermo::parsePendingCommands(json, pending, thermo::MAX_PENDING_COMMANDS));
  TEST_ASSERT_EQUAL_STRING("-Bad", pending[0].id);
  TEST_ASSERT_FALSE(pending[0].command.has_value());
}

void test_null_or_garbage_yields_nothing() {
  PendingCommand pending[thermo::MAX_PENDING_COMMANDS];
  TEST_ASSERT_EQUAL(0, thermo::parsePendingCommands("null", pending, thermo::MAX_PENDING_COMMANDS));
  TEST_ASSERT_EQUAL(0, thermo::parsePendingCommands("{not json", pending, thermo::MAX_PENDING_COMMANDS));
}

void test_respects_capacity() {
  const char* json =
      "{\"a\":{\"type\":\"SILENCE\",\"by\":\"x\"},\"b\":{\"type\":\"SILENCE\",\"by\":\"x\"},"
      "\"c\":{\"type\":\"SILENCE\",\"by\":\"x\"}}";
  PendingCommand pending[2];
  TEST_ASSERT_EQUAL(2, thermo::parsePendingCommands(json, pending, 2));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_parses_valid_commands_in_order);
  RUN_TEST(test_parses_profile_commands);
  RUN_TEST(test_parses_custom_profile_command);
  RUN_TEST(test_parses_new_control_commands);
  RUN_TEST(test_reads_server_timestamp);
  RUN_TEST(test_only_recent_commands_are_fresh);
  RUN_TEST(test_invalid_command_keeps_id_for_cleanup);
  RUN_TEST(test_null_or_garbage_yields_nothing);
  RUN_TEST(test_respects_capacity);
  return UNITY_END();
}
