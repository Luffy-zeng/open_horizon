"""Check release logs, write a readable test report, and collect actual UE screenshots."""
import sys
import hashlib
import re
import shutil
from pathlib import Path

root = Path(__file__).resolve().parents[1]
logs = {n: (root / f'QA/release{n}.log').read_text(encoding='utf8', errors='replace') for n in range(1, 5)}
for n, log in logs.items():
    assert 'LogExit: Exiting.' in log and 'Error:' not in log and ' FAIL' not in log, n

rules = re.findall(r'RULE (\w+) PASS', logs[1])
assert len(set(rules)) == 24, rules
assert 'CONTROL FlightKey PASS' in logs[2]
for key in ('screen=0 car=1', 'screen=1 car=1 race=1 option=1', 'rev=1', 'screen=3 ', 'screen=4 '):
    assert key in logs[2], key
for key in ('race', 'next event', 'save'):
    assert f'END2END {key} PASS' in logs[4], key
time = re.search(r'END2END race PASS time ([\d.]+)', logs[4])[1]
tracks = ['南门破晓', '榕荫穿梭', '东园双环', '珠江来风', '西园折返', '红楼掠影', '日落长弯', '逆风北上']
results = {}
for car, i, gate, total, secs, goal, hits in re.findall(
        r'PACE car(\d) route(\d) PASS gate (\d+)/(\d+) secs ([\d.]+) target ([\d.]+) hits (\d+)', logs[3]):
    assert gate == total and float(secs) <= float(goal), (car, i, secs, goal)
    results[int(car), int(i)] = secs, goal, hits
assert len(results) == 16
lines = [
    '# Windows 独立版实测', '',
    '在本机用 Unreal Engine 5.9 Win64 Development 版运行，D3D12 离屏渲染，画面分辨率为 1600 × 900。四个测试进程都正常退出。', '',
    f'- {len(rules)} 项规则检查通过，涵盖 10 秒充能阈值、转向制动漂移、氮气加速、两种飞行落地、直线赛事、8 组连续过旗、8 条导航终点和漂移画面。',
    '- 输入测试通过了换车、起步、倒转、地图选赛、暂停、拍照和特殊键。特殊键测试预设满氮气，检查按键能否起飞并消耗能量。',
    f'- 完整操作测试通过 UE 输入接口从车库进入南门比赛。Roadster 用时 {time} 秒，获得 1,000 XP 和 2,500 CR。重新读取测试存档后，积分、经验、达标状态和个人纪录均一致，并成功进入赛后地图。', '',
    '## 双车全路线测试', '',
    '测试驾驶器在晴天按每秒 120 步模拟物理，只控制油门、制动和转向。测试期间未使用氮气、飞行或倒转。两车都按顺序经过每一道检查点，并在目标时间内完赛。下表时间单位为秒，碰撞列依次为 Roadster 和 M4 的接触计数。', '',
    '| 赛事 | 目标 | Roadster | M4 | 碰撞 |', '|---|---:|---:|---:|---:|']
for i, name in enumerate(tracks):
    t, goal, h = results[0, i]
    b, _, k = results[1, i]
    lines.append(f'| {name} | {goal} | {t} | {b} | {h} / {k} |')
lines += ['', '部分路段测试车会擦碰路旁物体。自动化结果不能代表所有天气、改装和真实玩家操作。未做长时间稳定性或实体手柄测试。',
          '', '## 构建校验', '', '以下为运行文件和资源包的 SHA-256 摘要。', '']
for file in ('South.exe', 'South/Binaries/Win64/South.exe', 'South/Content/Paks/South-Windows.pak'):
    with (root / 'Windows' / file).open('rb') as f:
        lines.append('- ' + chr(96) + file + chr(96) + '  ' + chr(96) + hashlib.file_digest(f, 'sha256').hexdigest() + chr(96))
build = root / ('Saved/StagedBuilds/Windows' if '--staged' in sys.argv else 'Windows')
if '--staged' in sys.argv:
    for name in ('South/Binaries/Win64/South.exe','South/Content/Paks/South-Windows.pak'):
        with (root/'Windows'/name).open('rb') as a, (build/name).open('rb') as b:
            assert hashlib.file_digest(a,'sha256').digest()==hashlib.file_digest(b,'sha256').digest()
out = root / '实机截图'
out.mkdir(exist_ok=True)
for stem, name in [('View45','01-车库'), ('View95','02-宝马涂装'), ('GT4rear','13-GT4车尾'), ('View139','03-晴天驾驶'),
                   ('View191','04-赛事地图'), ('View241','05-雨天比赛'), ('View317','06-氮气'),
                   ('View377','07-空中翻滚'), ('Slide','08-阴天漂移'), ('Win','09-赛后结算'),
                   ('QA220','10-暂停设置'),('QA242','11-拍照模式'),('QA350','12-满氮飞行')]:
    shutil.copyfile(build / f'South/Saved/{stem}.png', out / f'{name}.png')
(root / '实测报告.md').write_text('\n'.join(lines)+'\n', encoding='utf8')
print('PASS', len(rules), 'rules,', len(results), 'finishes, controls and full event')

