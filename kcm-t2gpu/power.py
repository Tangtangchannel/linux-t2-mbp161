#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-or-later
"""One-shot pkexec helper. No shell, user paths, user config, or raw register access."""
import fcntl
import os
from pathlib import Path
import re
import sys
import time

PCI = Path('/sys/bus/pci/devices')
AMD = PCI/'0000:03:00.0'
INTEL = PCI/'0000:00:02.0'
AUDIO = PCI/'0000:03:00.1'
FILES = dict(model=Path('/sys/class/dmi/id/product_name'),cmd=Path('/proc/cmdline'),
             pci=AMD/'power_state', runtime=AMD/'power/runtime_status', control=AMD/'power/control',
             audio=AUDIO/'power/runtime_status', dpm=AMD/'power_dpm_force_performance_level',
             switch=Path('/sys/kernel/debug/vgaswitcheroo/switch'),
             clients=Path('/sys/kernel/debug/dri/0000:03:00.0/clients'))
IDS = dict(vendor='0x1002',device='0x7340',subsystem_vendor='0x106b',subsystem_device='0x0210',revision='0x43')

class Blocked(Exception): pass

def require(condition, message):
    if not condition: raise Blocked(message)

class Hardware:
    def read(self, key):
        return FILES.get(key, AMD/key).read_text(errors='replace').strip()

    def write(self, key, value):
        require((key,value) in {('switch','OFF'),('switch','ON'),('dpm','auto')}, '不支持此操作')
        with FILES[key].open('r+') as out:
            require(out.write(value)==len(value), '写入失败')

    def drivers(self):
        return all((path/'driver').resolve(strict=True).name==driver for path,driver in
                   [(AMD,'amdgpu'), (INTEL,'i915'), (AUDIO,'snd_hda_intel')])

    def intel_panel(self):
        return any(f.read_text().strip()=='enabled' for f in (INTEL/'drm').glob('card*/card*-eDP-*/enabled'))

    def amd_idle_outputs(self):
        ports = list((AMD/'drm').glob('card*/card*-*'))
        return bool(ports) and all((p/'enabled').read_text().strip()=='disabled' and
                                   (p/'status').read_text().strip()=='disconnected' for p in ports)

    def check_render(self):
        nodes = list((AMD/'drm').glob('renderD[0-9]*'))
        require(len(nodes)==1,'复电后未找到唯一渲染节点')
        fd = os.open('/dev/dri/'+nodes[0].name,os.O_RDWR | os.O_NOFOLLOW | os.O_CLOEXEC)
        os.close(fd)

    def route(self):
        args = self.read('cmd').split()
        require('apple_gmux.force_igd=1' in args and not any(x.startswith(('apple_gmux.force_dis=', 'i915.disable_display=')) for x in args),
                '请从第 2 项 Hybrid 启动，内屏须由 Intel 驱动')
        require(self.drivers() and self.intel_panel(),'未确认 Intel 内屏或双显卡驱动')
        rows = self.read('switch').splitlines()
        require(len(rows)==3 and all(sum(bool(re.fullmatch(expr,row)) for row in rows)==1 for expr in (
            r'\d+:IGD:\+:Pwr:0000:00:02\.0',r'\d+:DIS: :(?:Pwr|Off):0000:03:00\.0',
            r'\d+:DIS-Audio: :(?:Dyn)?(?:Pwr|Off):0000:03:00\.1')),
            '内核未确认独显为可手动控制的备用设备')
        return any(':DIS: :Off:' in row for row in rows)

    def idle(self):
        require(not self.route() and self.read('pci')=='D0' and self.read('runtime')=='active'
                and self.read('control')=='on','独显已关闭或由驱动管理，不能强制断电')
        require(self.amd_idle_outputs(),'请先断开所有 AMD 显示输出')
        require(self.read('audio')=='suspended','HDMI 音频仍在使用')
        clients = self.read('clients').splitlines()
        require(clients and clients[0].split()[:3]==['command','tgid','dev'],'无法验证 DRM 客户端列表')
        require(len(clients)==1, f'仍有 {len(clients)-1} 个独显连接。请退出使用 AMD 的程序，并检查 Intel 专用桌面设置。')

    def verify(self,off):
        for _ in range(10):
            time.sleep(.2)
            if self.route()==off and self.read('pci')==('D3cold' if off else 'D0'):
                if not off: self.check_render()
                return
        raise Blocked('PCI 状态与内核供电状态不一致')

    def change(self,action):
        require(action in ('on','off','auto'),'不支持此操作')
        require(self.read('model')=='MacBookPro16,1' and all(self.read(k)==v for k,v in IDS.items()),
                '硬件型号不匹配')
        if action=='auto':
            require(self.read('pci')=='D0' and self.read('runtime')=='active','独显未处于工作状态')
            self.write('dpm','auto')
            require(self.read('dpm')=='auto','无法确认自动调频')
            return '已恢复 AMD 驱动自动调频'
        if action=='on':
            if self.route(): self.write('switch','ON')
            self.verify(False)
            return '独显已复电，渲染节点可以打开'
        self.idle()
        time.sleep(.4)
        self.idle()
        try:
            self.write('switch','OFF')
            self.verify(True)
        except (Blocked,OSError) as err:
            try:
                self.write('switch','ON')
                self.verify(False)
            except (Blocked,OSError):
                raise Blocked('无法确认独显状态，自动复电未验证。请保持 Intel 输出并检查内核日志。') from err
            raise Blocked('未确认 D3cold，已恢复供电') from err
        return '内核报告独显已关闭（Off / D3cold）'

def main():
    require(len(sys.argv)==2 and os.geteuid()==0,'需要管理员认证')
    with open('/run/t2-gpu-power.lock','a') as lock:
        fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        print(Hardware().change(sys.argv[1]))

if __name__=='__main__':
    try: main()
    except Blocked as err: sys.exit(str(err))
    except BlockingIOError: sys.exit('另一个供电操作正在执行')
    except OSError as err: sys.exit(f'内核接口不可用或未能验证，请检查设备状态（errno {err.errno}）')
