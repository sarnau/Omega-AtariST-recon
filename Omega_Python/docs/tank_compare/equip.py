"""Equipment, cost (dsgscr.c parts[], crdok.c) and derived numbers
(operand.c/usefuel.c/tnkmove.c/dofire.c/batlset.c tables) per tank."""
import io, contextlib, os, sys
REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, REPO)
from omega_sim.data.game_data import GameData
with contextlib.redirect_stdout(io.StringIO()):
    gd = GameData(os.path.join(REPO, 'disk'), load_assets=False)
CLS = ["None","Cougar X","Sherman M7","Olympia II","Bradley M4","Mercury","Centaur","Challenger","M5 Turtle","Britannia","Bentley"]
CLSC = [0,200,350,500,650,750,825,975,1100,1500,2000]
FUELC = [0,20,60,100,140,180,250,300]
DRV = ["None","Light","Standard","Heavy","Turbo","Dual-Turbo","Gyro","Flux","Fission","Fusion","Ion"]
DRVC = [0,150,275,400,525,700,900,1200,1500,2000,2500]
WPN = ["None","Piercing","Explosive","HEAT","Laser","Turbo Laser","Gauss Gun","Plasma Gun","Nuke"]
WPNC = [0,175,250,475,675,750,900,1300,1800]
SCN = ["None","20/30","20/45","20/60","35/30","35/45","35/60","50/30","50/45","50/60","50/90"]
SCNC = [0,100,150,225,300,375,500,650,750,850,1000]
SPC = ["Energy Miser","Comm-Link","Repair Kit","Scanner Lock","Listener","Jammer","Launcher","Shield","Accelerator"]
SPA = ["EM","CL","RK","SL","LI","JM","LA","SH","AC"]
SPCC = [250,325,375,450,500,750,800,1450,1975]
mvcost = [0,5,10,0,5,5,0,10,5,5,0]
cpuadj = [0,8,4,0,-3,-6,-7,-10,-13,-17,-20]
clsred = [0,0,0,2,0,2,1,2,1,1]
amphib = [0,0,1,0,0,1,0,0,1,1,1]
cpuspd = [0,159,116,95,116,159,95,116,159,116,159]
hitdmg = [[10,15,18,23,28,15,40,61],[8,10,23,28,40,56,23,61],[4,10,15,18,35,15,45,45],[4,10,15,10,15,15,61,45],[4,10,15,10,15,61,61,45]]
wait = {1:50,2:50,3:50,8:50,4:30,5:30,6:40,7:40}
names = sys.argv[1:] or ['OGRE','EIDOLON','PANDA','MIRAGE','BUSTER','DINKY','DUCKY','INTREPID','HUNTER','SCOUT','STRIKER','WANDER','VIPER','APEX']
for n in names:
    t = gd.load_tank(n, strict=False)
    c, f, d, w, s = t.tank_class, t.fuel_cells, t.drive_system, t.weapon, t.scanner
    sp = [i for i in range(9) if t.special_items[i]]
    cost = CLSC[c] + FUELC[f] + DRVC[d] + WPNC[w] + SCNC[s] + sum(SPCC[i] for i in sp)
    clock = cpuspd[d] * (2 if 0 in sp else 1)
    calls = -(-clock // 3)
    print(f"{n:9} {CLS[c]:11} fuel{f}({f*10}) {DRV[d]:10} {WPN[w]:11} {SCN[s]:6} {','.join(SPA[i] for i in sp) or '-':14} "
          f"${cost:5} code={len(t.code)} mem={len(t.pcode)} movewait={40+mvcost[c]+cpuadj[d]} amphib={amphib[c]} "
          f"shift={clsred[c-1]} fireWait={wait.get(w)} dmg(int,arm,trd,wpn,scn)={[r[w-1] for r in hitdmg]} "
          f"usefuel/unit={calls} total={calls*f*10}")
