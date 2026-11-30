import unittest

from tools.serial_logger.parsing import (
    READING_COLUMNS,
    Event,
    Header,
    Log,
    Reading,
    Summary,
    parse_line,
)


def reading(uptime_s: int, inside: str) -> Reading:
    parsed = parse_line(f"{uptime_s},{inside},25.1,54,10.4,0,0,1,1,0,OK,2.0,8.0,12.1,0,")
    assert isinstance(parsed, Reading)
    return parsed


class ParseLineTest(unittest.TestCase):
    def test_reading(self) -> None:
        parsed = parse_line("18,23.75,25.9,55,10.4,0,0,1,1,0,OK,15.0,25.0,12.1,0,")
        assert isinstance(parsed, Reading)
        self.assertEqual(parsed.uptime_s, 18)
        self.assertEqual(parsed.inside_c, 23.75)
        self.assertEqual(parsed.alarm_reason, "OK")
        self.assertEqual(parsed.safe_band_c, (15.0, 25.0))

    def test_reading_with_missing_sensors(self) -> None:
        parsed = parse_line("20,,,,,0,0,0,1,1,SENSOR_FAULT,15.0,25.0,,,")
        assert isinstance(parsed, Reading)
        self.assertIsNone(parsed.inside_c)

    def test_event_with_and_without_detail(self) -> None:
        self.assertEqual(
            parse_line("EVENT,16,LOCKED,Daniell"), Event(16, "LOCKED", "Daniell")
        )
        self.assertEqual(
            parse_line("EVENT,16,DOOR_CLOSED,"), Event(16, "DOOR_CLOSED", "")
        )
        self.assertEqual(
            parse_line("EVENT,9,ITEM_REMOVED,Dan -20% UPPER"),
            Event(9, "ITEM_REMOVED", "Dan -20% UPPER"),
        )

    def test_header_logs_and_noise(self) -> None:
        header = ",".join(READING_COLUMNS)
        self.assertIsInstance(parse_line(header), Header)
        self.assertIsInstance(parse_line("LOG,oled found at 0x3C"), Log)
        self.assertIsInstance(parse_line("RESULT,DS18B20,OK,23 C"), Log)
        self.assertIsNone(parse_line("rst:0x1 (POWERON_RESET),boot:0x17"))
        self.assertIsNone(
            parse_line("[    51][E][esp32-hal-ledc.c:206] ledcAttachChannel()")
        )
        self.assertIsNone(parse_line(""))


class SummaryTest(unittest.TestCase):
    def test_time_weighted_in_range_percentage(self) -> None:
        summary = Summary()
        for item in (reading(0, "5.0"), reading(30, "9.0"), reading(40, "5.0")):
            summary.add_reading(item)
        pct = summary.in_range_pct
        assert pct is not None
        self.assertAlmostEqual(pct, 75.0)
        self.assertEqual(summary.min_c, 5.0)
        self.assertEqual(summary.max_c, 9.0)
        self.assertEqual(summary.duration_s, 40)

    def test_board_reset_does_not_count_negative_time(self) -> None:
        summary = Summary()
        summary.add_reading(reading(100, "5.0"))
        summary.add_reading(reading(2, "5.0"))
        self.assertEqual(summary.observed_s, 0)

    def test_counts_events(self) -> None:
        summary = Summary()
        summary.add_event(Event(1, "ACCESS_GRANTED", "Daniell"))
        summary.add_event(Event(2, "ACCESS_GRANTED", "Daniell"))
        self.assertEqual(summary.events["ACCESS_GRANTED"], 2)

    def test_band_override(self) -> None:
        summary = Summary(band_override_c=(0.0, 30.0))
        for item in (reading(0, "5.0"), reading(30, "9.0"), reading(40, "5.0")):
            summary.add_reading(item)
        self.assertEqual(summary.in_range_pct, 100.0)

    def test_no_data(self) -> None:
        self.assertIsNone(Summary().in_range_pct)


if __name__ == "__main__":
    unittest.main()
