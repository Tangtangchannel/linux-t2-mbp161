#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-or-later
"""One-shot pkexec helper. No shell, user paths, user config, or raw register access."""
import fcntl
import os
from pathlib import Path
import re
import sys
import subprocess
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

ONCE = Path('/sys/firmware/efi/efivars/LoaderEntryOneShot-4a67b082-0a4c-41cf-b6c7-440b29bb8c4f')
ENTRIES = {
    'intel-only':('01-igpu.conf','arch-linux-t2.efi','apple_gmux.force_igd=1','module_blacklist=amdgpu'),
    'amd-only':('05-amd-zen.conf','arch-linux-t2-mbp161-amd-zen.efi','apple_gmux.force_dis=1','module_blacklist=i915'),
    'assist':('06-amd-assist.conf','arch-linux-t2-mbp161-amd-zen-assist.efi','apple_gmux.force_dis=1','i915.disable_display=1')
}

def get_once():
    try: raw=ONCE.read_bytes()
    except FileNotFoundError: return ''
    require(len(raw)>6 and len(raw)%2==0,'无法读取一次性启动项')
    return raw[4:].decode('utf-16-le',errors='replace').rstrip('\x00')

def set_once(entry):
    result=subprocess.run(['/usr/bin/bootctl','--esp-path=/efi','--no-pager','set-oneshot',entry],
                          timeout=10,capture_output=True)
    require(result.returncode==0,'设置一次性启动项失败。请在启动菜单手动选择。')

def validate_entry(target):
    entry,image,route,mode=ENTRIES[target]
    fields={}
    for line in Path('/efi/loader/entries',entry).read_text().splitlines():
        pair=line.split(None,1)
        if len(pair)==2 and pair[0] in ('efi','options'):
            require(pair[0] not in fields,'启动项有重复字段')
            fields[pair[0]]=pair[1]
    options=fields.get('options','').split()
    gpu_options=[s for s in options if s.startswith(('apple_gmux.force_', 'module_blacklist=', 'i915.disable_display='))]
    require(fields.get('efi')=='/EFI/Arch/'+image and Path('/efi/EFI/Arch',image).stat().st_size>0
            and sorted(gpu_options)==sorted([route,mode]),'启动项或显卡参数已变化，请检查启动菜单')

def schedule(action):
    target=action.removeprefix('cancel-')
    require(target in ENTRIES,'无效的启动模式')
    entry=ENTRIES[target][0]
    cancel=target!=action
    if not cancel: validate_entry(target)
    require(get_once()==(entry if cancel else ''),'已有一次性启动计划或计划已变化，未覆盖')
    desired='' if cancel else entry
    set_once(desired)
    require(get_once()==desired,'一次性启动项未确认，请核对启动菜单')
    return '已取消一次性启动计划' if cancel else '下次启动已安排。请保存工作后自行重启，默认项保持不变。'

SLOT = '0000:00:02.0'
I915 = Path('/sys/bus/pci/drivers/i915')
CLIENTS = Path('/sys/kernel/debug/dri/0000:00:02.0/clients')
NO_DISPLAY = Path('/sys/module/i915/parameters/disable_display')
GMUX = Path('/sys/module/apple_gmux/parameters/force_dis')
OFFLINE = 't2-gpu-offline'

def intel_write(path,value):
    require((path,value) in {(INTEL/'driver_override',OFFLINE),(INTEL/'driver_override','\n'),
                             (I915/'bind',SLOT),(I915/'unbind',SLOT)}, '无效的核显操作')
    require(path.write_text(value)==len(value),'写入核显控制接口失败')

class Hardware:
    def intel(self,action):
        require(action in ('online','offline'),'不支持此操作')
        args=self.read('cmd').split()
        require('apple_gmux.force_dis=1' in args and 'i915.disable_display=1' in args
                and not any(arg.startswith('apple_gmux.force_igd=') for arg in args),
                '只允许在第 4 项 Intel Assist 操作核显')
        require(all((INTEL/key).read_text().strip()==value for key,value in
                    {'vendor':'0x8086','device':'0x3e9b','subsystem_vendor':'0x106b',
                     'subsystem_device':'0x019c','boot_vga':'0'}.items()),'核显身份或启动状态不匹配')
        def amd_ready():
            return (GMUX.read_text().strip()=='Y' and (AMD/'boot_vga').read_text().strip()=='1'
                    and (AMD/'driver').resolve().name=='amdgpu' and self.read('pci')=='D0'
                    and (any(f.read_text().strip()=='enabled'
                                        for f in (AMD/'drm').glob('card*/card*-eDP-*/enabled'))))
        require(amd_ready(),'必须先由 AMD 驱动内屏')
        driver=INTEL/'driver'
        override=INTEL/'driver_override'
        def nodes(pattern): return list((INTEL/'drm').glob(pattern))
        if action=='online':
            require(not driver.exists() and override.read_text().strip()==OFFLINE,
                    '只能恢复由本程序下线的核显')
            intel_write(override,'\n')
            try:
                if not driver.exists(): intel_write(I915/'bind',SLOT)
                require(driver.resolve()==I915 and len(nodes('renderD*'))==1,'核显重新绑定未验证，请重启恢复')
            except (Blocked,OSError):
                if not driver.exists(): intel_write(override,OFFLINE)
                raise
            return 'i915 已绑定，渲染节点已恢复。KWin 未重新发现核显时需重新登录。'
        def idle():
            require(amd_ready() and not self.intel_panel(),'内屏状态已变化')
            require(driver.resolve()==I915 and NO_DISPLAY.read_text().strip()=='Y','未确认 i915 处于辅助模式')
            require(all(f.read_text().strip()=='disabled' for f in nodes('card*/card*-*/enabled')),
                    'Intel 仍有活动输出')
            rows=CLIENTS.read_text(errors='replace').strip().splitlines()
            require(rows and rows[0].split()[:3]==['command','tgid','dev'],'无法确认核显占用')
            require(len(rows)==1,f'核显仍有 {len(rows)-1} 个连接。请关闭占用程序或预约在登录前下线。')
        require(override.read_text().strip() in ('','(null)'),'核显已有驱动绑定策略')
        idle()
        time.sleep(.3)
        idle()
        intel_write(override,OFFLINE)
        try:
            idle()
            if driver.exists(): intel_write(I915/'unbind',SLOT)
            require(not driver.exists() and not nodes('renderD*') and not nodes('card[0-9]*')
                    and override.read_text().strip()==OFFLINE and amd_ready(),
                    '下线未验证，请检查设备状态')
        except (Blocked,OSError):
            intel_write(override,'\n')
            if not driver.exists() and I915.exists(): intel_write(I915/'bind',SLOT)
            raise
        return '核显已下线，驱动与渲染节点均已释放。重启后自动恢复。'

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
        if action.removeprefix('cancel-') in ENTRIES:
            require(self.read('model')=='MacBookPro16,1','硬件型号不匹配')
            return schedule(action)
        require(action in ('on','off','auto','offline','online'),'不支持此操作')
        require(self.read('model')=='MacBookPro16,1' and all(self.read(k)==v for k,v in IDS.items()),
                '硬件型号不匹配')
        if action in ('offline','online'): return self.intel(action)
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
