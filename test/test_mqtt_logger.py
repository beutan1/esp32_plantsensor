import importlib.util
import json
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("mqtt_logger", ROOT / "mqtt_logger.py")
logger = importlib.util.module_from_spec(spec)
spec.loader.exec_module(logger)


class LoggerTests(unittest.TestCase):
    def test_config_uses_file_and_rejects_missing_values(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "secrets.env"
            path.write_text('BROKER=example.test\nUSERNAME=test\nPASSWORD="a#b"\nPORT=8883\n')
            config = logger.load_config(path)
            self.assertEqual(config["password"], "a#b")
            self.assertEqual(config["port"], 8883)
            path.write_text("BROKER=example.test\n")
            with self.assertRaisesRegex(ValueError, "USERNAME, PASSWORD"):
                logger.load_config(path)

    def test_message_and_connection_events_are_saved(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "readings.jsonl"
            data = {"logfile": path, "topic": "plant/T19/telemetry"}
            client = Mock()
            client.subscribe.return_value = (0, 7)
            ok = SimpleNamespace(is_failure=False)
            logger.on_connect(client, data, None, ok, None)
            logger.on_subscribe(client, data, 7, [ok], None)
            logger.on_message(client, data, SimpleNamespace(
                topic=data["topic"], payload=b'{"temp_c":null,"soil_pct":42}'
            ))
            logger.on_disconnect(client, data, None, "lost", None)
            records = [json.loads(line) for line in path.read_text().splitlines()]
            self.assertEqual([r["event"] for r in records],
                             ["connected", "subscribed", "message", "disconnected"])
            self.assertEqual(json.loads(records[2]["payload"])["temp_c"], None)
            self.assertTrue(records[2]["timestamp"].endswith("+00:00"))

    def test_subscription_rejection_is_not_silent(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "readings.jsonl"
            data = {"logfile": path, "topic": "plant/T19/telemetry"}
            with self.assertRaisesRegex(RuntimeError, "subscription rejected"):
                logger.on_subscribe(None, data, 1, [SimpleNamespace(is_failure=True)], None)
            self.assertEqual(json.loads(path.read_text())["event"], "subscribe_failed")


if __name__ == "__main__":
    unittest.main()
