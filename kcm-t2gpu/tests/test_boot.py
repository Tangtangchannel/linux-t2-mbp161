import unittest
from unittest.mock import patch
import power as p

class NextBoot(unittest.TestCase):
    def setUp(self):
        self.slot=''
        def setonce(value):
            self.slot=value
        self.writes=patch('power.set_once',side_effect=setonce).start()
        patch('power.get_once',side_effect=lambda:self.slot).start()
        patch('power.validate_entry').start()
        self.addCleanup(patch.stopall)
    def test_targets(self):
        for action,entry in [('intel-only','01-igpu.conf'),('amd-only','05-amd-zen.conf'),('assist','06-amd-assist.conf')]:
            p.schedule(action)
            self.assertEqual(self.slot,entry)
            p.schedule('cancel-'+action)
            self.assertFalse(self.slot)
    def test_other_request_safe(self):
        for self.slot in ['windows','01-igpu.conf']:
            for op in ['amd-only','cancel-amd-only','other']:
                with self.assertRaises(p.Blocked): p.schedule(op)
        self.writes.assert_not_called()
    def test_readback(self):
        self.writes.side_effect=None
        with self.assertRaises(p.Blocked): p.schedule('assist')
