import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import power as p

class IntelTests(unittest.TestCase):
    def setUp(self):
        root = tempfile.TemporaryDirectory()
        self.addCleanup(root.cleanup)
        base=Path(root.name)
        self.amd, self.intel = base/'amd', base/'intel'
        for k,v in dict(AMD=self.amd,INTEL=self.intel,I915=base/'i915',CLIENTS=base/'clients',NO_DISPLAY=base/'no-display',GMUX=base/'gmux').items():
            pa=patch.object(p,k,v)
            pa.start()
            self.addCleanup(pa.stop)
        self.dev = p.Hardware()
        self.cmd='rw apple_gmux.force_dis=1 i915.disable_display=1'
        self.dev.read=lambda k: self.cmd if k=='cmd' else 'D0'
        for k,v in {'vendor':'0x8086','device':'0x3e9b','subsystem_vendor':'0x106b','subsystem_device':'0x019c','boot_vga':'0','driver_override':'(null)'}.items():
            self.put(self.intel/k,v)
        self.put(self.amd/'boot_vga','1')
        self.put(self.amd/'drm/card2/card2-eDP-1/enabled','enabled')
        (base/'amdgpu').mkdir()
        (self.amd/'driver').symlink_to(base/'amdgpu')
        p.I915.mkdir()
        self.put(p.GMUX,'Y')
        self.put(p.NO_DISPLAY,'Y')
        self.put(p.CLIENTS,'command tgid dev master a uid magic name id')
        self.link=self.intel/'driver'
        self.node=self.intel/'drm/renderD128'
        self.bind()
        self.actions=[]
        def write(path,data):
            self.actions.append(path.name)
            if path.name=='unbind':
                self.link.unlink()
                self.node.unlink()
            elif path.name=='bind': self.bind()
            else: self.put(path,data.strip() or '(null)')
        pa=patch('power.intel_write',write)
        pa.start()
        self.addCleanup(pa.stop)
        pa=patch('power.time.sleep')
        pa.start()
        self.addCleanup(pa.stop)
    def put(self,path,value):
        path.parent.mkdir(exist_ok=True,parents=True)
        path.write_text(value)
    def bind(self):
        self.link.symlink_to(p.I915)
        self.put(self.node,'')
    def test_round_trip(self):
        self.dev.intel('offline')
        self.assertFalse(self.link.exists())
        self.dev.intel('online')
        self.assertTrue(self.node.exists())
        self.assertEqual(self.actions,['driver_override','unbind','driver_override','bind'])
    def test_refuses_unsafe(self):
        for file,bad in [(p.CLIENTS,'command tgid dev\nkwin 42'),(p.GMUX,'N'),(p.NO_DISPLAY,'N'),
                         (self.intel/'driver_override','vfio-pci'),(self.amd/'boot_vga','0'),
                         (self.amd/'drm/card2/card2-eDP-1/enabled','disabled')]:
            old=file.read_text()
            self.put(file,bad)
            with self.assertRaises(p.Blocked): self.dev.intel('offline')
            self.put(file,old)
        for args in ['apple_gmux.force_dis=1 module_blacklist=i915','apple_gmux.force_igd=1',self.cmd+' apple_gmux.force_igd=1']:
            self.cmd=args
            with self.assertRaises(p.Blocked): self.dev.intel('offline')
        self.assertFalse(self.actions)
    def test_failure_restores_override(self):
        with patch('power.intel_write',side_effect=[None,OSError(),None]) as writer:
            with self.assertRaises(OSError): self.dev.intel('offline')
            self.assertEqual(writer.call_args.args[1],'\n')

if __name__=='__main__': unittest.main()
