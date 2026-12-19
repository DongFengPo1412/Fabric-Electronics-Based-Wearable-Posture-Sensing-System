import importlib.util
from pathlib import Path
import unittest
from unittest.mock import MagicMock, patch

path=Path(__file__).parents[1]/'tools/telemetry_receiver.py'
spec=importlib.util.spec_from_file_location('receiver',path);receiver=importlib.util.module_from_spec(spec);spec.loader.exec_module(receiver)


class Tests(unittest.TestCase):
    def test_idle_reconnect_and_valid_frame_deadline(self):
        listener = MagicMock()
        stale, active = MagicMock(), MagicMock()
        listener.accept.side_effect = [(stale, 'old'), (active, 'new'), KeyboardInterrupt]
        stale.recv.side_effect = [receiver.socket.timeout(), b'invalid\n', b'partial']
        active.recv.side_effect = [b'PKT:P=1,R=2,A=1\n', b'I am Esp8266\r\n', b'']
        with patch.object(receiver.socket, 'socket') as factory, \
                patch.object(receiver.time, 'monotonic', side_effect=[0, 0, 2, 4, 6, 6, 6, 11, 13, 13, 14]), \
                patch('builtins.print'):
            factory.return_value.__enter__.return_value = listener
            with self.assertRaises(KeyboardInterrupt):
                receiver.serve('localhost', 8080)
        stale.__exit__.assert_called_once()
        self.assertEqual(stale.recv.call_count, 3)
        active.sendall.assert_called_once_with(b'Greeting accepted\n')
        active.__exit__.assert_called_once()

    def test_valid_sample(self):
        self.assertEqual(receiver.parse_packet('PKT:P=-30.50,R=36.00,A=1.00'),{'pitch':-30.5,'roll':36.0,'accel':1.0})
    def test_legacy_greeting(self):
        self.assertEqual(receiver.parse_packet('I am Esp8266'),{'type':'greeting'})
    def test_malformed_or_nonfinite_samples(self):
        for sample in ('PKT:P=1,R=2','PKT:P=1,R=2,A=1x','PKT:P=1e999,R=0,A=1','x'*257):
            with self.subTest(sample=sample[:30]),self.assertRaises(ValueError):receiver.parse_packet(sample)


if __name__=='__main__':unittest.main()
