import unittest
from unittest.mock import patch
import power as p

class TestPower(unittest.TestCase):
    def setUp(self):
        self.dev = p.Hardware()
        self.data = dict(model="MacBookPro16,1", vendor="0x1002", device="0x7340",
                         subsystem_vendor="0x106b", subsystem_device="0x0210", revision="0x43",
                         cmd="rw apple_gmux.force_igd=1", pci="D0", runtime="active",
                         control="on", audio="suspended", dpm="auto",
                         switch="0:IGD:+:Pwr:0000:00:02.0\n1:DIS: :Pwr:0000:03:00.0\n2:DIS-Audio: :Pwr:0000:03:00.1",
                         clients="command tgid dev master a uid magic name id")
        self.dev.read = self.data.__getitem__
        self.dev.intel_panel = lambda: True
        self.dev.amd_idle_outputs = lambda: True
        self.dev.drivers = lambda: True
        self.dev.check_render = lambda: None
        self.log = []
        def write(key, value):
            self.log.append((key, value))
            if key == 'switch':
                off = value == 'OFF'
                self.data['pci'] = 'D3cold' if off else 'D0'
                self.data['switch'] = self.data['switch'].replace('DIS: :Pwr' if off else 'DIS: :Off', 'DIS: :Off' if off else 'DIS: :Pwr')
            else: self.data[key] = value
        self.dev.write = write
        self.patch = patch('power.time.sleep')
        self.patch.start()
        self.addCleanup(self.patch.stop)

    def test_cycle(self):
        self.dev.change('off')
        self.dev.amd_idle_outputs = lambda: False
        self.dev.change('on')
        self.assertEqual(self.log, [('switch','OFF'),('switch','ON')])

    def test_rejects(self):
        for key, value in [('model','Other'),('device','0x1234'),('cmd','apple_gmux.force_dis=1'),
                           ('cmd','apple_gmux.force_igd=1 i915.disable_display=1'),('audio','active'),
                           ('control','auto'),('runtime','suspending'),('pci','unknown'),
                           ('clients',''),('clients',self.data['clients']+'\nkwin_wayland 42'),
                           ('switch',''), ('switch',self.data['switch'].replace('DIS: :Pwr','DIS: :DynPwr')),
                           ('switch',self.data['switch'].replace('IGD:+','IGD: ')),
                           ('switch',self.data['switch'].replace('DIS: ','DIS:+'))]:
            with self.subTest(key=key,value=value), patch.dict(self.data,{key:value}):
                with self.assertRaises(p.Blocked): self.dev.change('off')
                self.assertFalse(self.log)
        for attr in ['intel_panel','amd_idle_outputs','drivers']:
            with patch.object(self.dev,attr,return_value=False), self.assertRaises(p.Blocked):
                self.dev.change('off')
        for action in ['ON','MDIS','bad','voltage']:
            with self.assertRaises(p.Blocked): self.dev.change(action)
        self.assertFalse(self.log)

    def test_second_check_and_recovery(self):
        with patch.object(self.dev,'amd_idle_outputs',side_effect=[True,False]), self.assertRaises(p.Blocked):
            self.dev.change('off')
        self.assertFalse(self.log)
        self.dev.write=lambda k,v: self.log.append((k,v))
        with self.assertRaises(p.Blocked): self.dev.change('off')
        self.assertEqual(self.log, [('switch','OFF'),('switch','ON')])

    def test_restore_dpm(self):
        self.data['cmd']='apple_gmux.force_dis=1'
        self.data['dpm']='low'
        self.dev.change('auto')
        self.assertEqual(self.log,[('dpm','auto')])

if __name__ == '__main__': unittest.main()
