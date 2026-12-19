import os, runpy, tempfile, unittest
from pathlib import Path

class Selection(unittest.TestCase):
    def setUp(self):
        self.assertTrue(Path('t2-gpu').is_file(), 'GPU selection utility missing')
        self.api = runpy.run_path('t2-gpu')
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        for slot, vendor, model, node in [('0000:03:00.0','0x1002','0x7340','renderD130'),
                                         ('0000:00:02.0','0x8086','0x3e9b','renderD128')]:
            p = self.root / slot
            (p/'drm'/node).mkdir(parents=True)
            (p/'vendor').write_text(vendor)
            (p/'device').write_text(model)
    def test_amd_does_not_inherit_intel(self):
        env = self.api['launch_env']('amd', {'DRI_PRIME':'1','MESA_VK_DEVICE_SELECT':'8086:3e9b!', 'LIBVA_DRIVER_NAME':'iHD'},self.root)
        self.assertEqual(env['DRI_PRIME'],'pci-0000_03_00_0')
        self.assertEqual(env['MESA_VK_DEVICE_SELECT'],'1002:7340!')
        self.assertNotIn('LIBVA_DRIVER_NAME',env)
    def test_intel_does_not_inherit_steam(self):
        env = self.api['launch_env']('intel',{'MESA_VK_DEVICE_SELECT':'1002:7340!','PATH':'/bin'},self.root)
        self.assertEqual(env['DRI_PRIME'],'pci-0000_00_02_0')
        self.assertEqual(env['MESA_VK_DEVICE_SELECT'],'8086:3e9b!')
        self.assertEqual(env['PATH'],'/bin')
    def test_no_driver(self):
        (self.root/'0000:00:02.0/drm/renderD128').rmdir()
        with self.assertRaises(RuntimeError):
            self.api['launch_env']('intel',{},self.root)
    def test_wrong_board(self):
        (self.root/'0000:03:00.0/device').write_text('0x0000')
        with self.assertRaises(RuntimeError):
            self.api['launch_env']('amd',{},self.root)
    def test_auto_follows_active_output(self):
        (self.root/'0000:03:00.0/drm/card2/card2-eDP-1').mkdir(parents=True)
        (self.root/'0000:03:00.0/drm/card2/card2-eDP-1/enabled').write_text('enabled\n')
        self.assertEqual(self.api['automatic'](self.root),'amd')
    def test_no_active_panel(self):
        with self.assertRaises(RuntimeError):
            self.api['automatic'](self.root)

if __name__=='__main__':
    unittest.main()
