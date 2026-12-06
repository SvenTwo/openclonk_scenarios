"""Run gameplay assertions in a disposable copy using the real graphical engine."""
import argparse, shutil, sys
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/'tools/agentic-editing'))
from ocworld.checkout import engine_checkout
from ocworld.runtime import smoke
p=argparse.ArgumentParser();p.add_argument('--player',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
a.output.mkdir(parents=True,exist_ok=False)
scenario=a.output/'Test.ocs';shutil.copytree(HERE/'CityLife.ocs',scenario)
s=scenario/'Script.c';text=s.read_text();text=text.replace('CityPlayer(plr,crew);','CityPlayer(plr,crew);\n    ScheduleCall(nil,Scenario.CityTest,2,1,plr);');s.write_text(text+'\n'+(HERE/'gameplay/Test.c').read_text())
r=smoke(scenario,a.player,a.output/'run',engine_checkout())
log=(a.output/'run/userdata/OpenClonk.log').read_text()
assert 'CITY_TEST_ALL_PASSED' in log, 'Gameplay test did not complete'
print('City Life gameplay assertions passed; '+r['log'])
