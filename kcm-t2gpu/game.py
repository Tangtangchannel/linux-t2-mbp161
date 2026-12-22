#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-or-later
"""Explicit opt-in game launcher. Only the fixed power helper runs via polkit."""
import os
from pathlib import Path
import subprocess
import sys
import time

AMD = Path('/sys/bus/pci/devices/0000:03:00.0')

def transition(op):
    message = ('即将恢复 AMD 独显供电，验证成功后启动游戏。继续吗？' if op=='on' else
               '游戏进程已退出 30 秒。是否恢复启动前的独显断电状态？请先确认其他独显程序也已退出。')
    zenity = '/usr/bin/zenity'
    result = subprocess.run([zenity, '--question','--default-cancel','--timeout=45',
                             '--title=显卡切换','--text='+message,
                             '--ok-label='+('确认复电' if op=='on' else '确认断电'),'--cancel-label=取消'])
    if result.returncode: return False
    result = subprocess.run(['/usr/bin/pkexec','--disable-internal-agent','/usr/lib/t2-gpu/power',op],
                            capture_output=True,text=True)
    if result.returncode:
        subprocess.run([zenity,'--warning','--no-markup','--title=独显供电',
                        '--text='+(result.stderr.strip() or '操作未完成，请检查显卡状态')[:240]])
    return result.returncode==0

def run(command):
    env = os.environ.copy()
    env.update(DRI_PRIME='pci-0000_03_00_0',MESA_VK_DEVICE_SELECT='1002:7340!')
    return subprocess.run(command,env=env).returncode

def launch(command,state):
    if state=='D0': return run(command)
    if state not in ('D3cold','D3hot') or not transition('on'): return 1
    code = run(command)
    time.sleep(30)
    transition('off')
    return code

if __name__=='__main__':
    if len(sys.argv)<2 or os.geteuid()==0:
        sys.exit('用普通用户运行 t2-gpu-game 游戏命令 [参数...]')
    try:
        if (AMD/'vendor').read_text().strip()!='0x1002' or (AMD/'device').read_text().strip()!='0x7340':
            sys.exit('没有找到匹配的 Radeon 独显')
        sys.exit(launch(sys.argv[1:],(AMD/'power_state').read_text().strip()))
    except OSError as err:
        sys.exit(str(err))
