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
  RUN_TEST(test_reads_server_timestamp);
  RUN_TEST(test_only_recent_commands_are_fresh);
  RUN_TEST(test_invalid_command_keeps_id_for_cleanup);
  RUN_TEST(test_null_or_garbage_yields_nothing);
  RUN_TEST(test_respects_capacity);
  return UNITY_END();
}
