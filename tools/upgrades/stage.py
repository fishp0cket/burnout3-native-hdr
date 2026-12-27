"""Apply Tour controls only to the compiler staging copy. Fail on upstream drift."""
from pathlib import Path
import sys
root = Path(sys.argv[1])
def unit(name, edits):
    path = root / (name + '.cpp')
    text = (Path(sys.argv[2])/path.name).read_text()
    tag = '// B3 Upgrades 03\n'
    if text.startswith(tag):
        raise SystemExit("Expected unmodified input units")
    for old,new,count in edits:
        if text.count(old)!=count:
            raise SystemExit(f'{name}: check upstream change around {old}')
        text=text.replace(old,new)
    changed=tag+'#include "b3host/tour03.h"\n'+text
    if not path.exists() or changed!=path.read_text():
        path.write_text(changed)

unit('func_001346C0',[
    ('SetCarNumbers__8CB3WorldFiii(D_00522660, self->field_A0, self->field_A4,', '''if (b3tour::sync_stage) b3tour::sync_stage();
        const int grid03 = b3tour::race && self->field_A0==1 && self->field_A8==0
            ? b3tour::rivals(self->field_A4) : self->field_A4;
        SetCarNumbers__8CB3WorldFiii(D_00522660, self->field_A0, grid03,''',1),
    ('i < self->field_A4;', 'i < grid03;',1)])
unit('B3AICar',[
    ('field_23D0 = (field_23D0 + (field_23E0 * p0));',
     '''if (p0>0.f && b3tour::get(b3tour::Aggression)) p0 *= b3tour::rate(b3tour::Aggression);
    field_23D0 = (field_23D0 + (field_23E0 * p0));''',1)])
unit('B3AIDriver_00143FA0',[
    ('    return r;','''    if (b3tour::get(b3tour::Catch)) {
        field_9DC *= b3tour::rate(b3tour::Catch);
        return b3tour::catchup(float(speed),float(r));
    }
    return r;''',1)])
unit('CalcSpeedMatchSpeed__11CB3AIDriverFf',[
    ('{ return static_cast<float>(self.cast<','{ float target03=static_cast<float>(self.cast<',1),
    ('CalcSpeedMatchSpeed(ps2f(a0))); }','CalcSpeedMatchSpeed(ps2f(a0))); return b3tour::pace(target03); }',1)])
unit('func_001B2BA0',[
    ('ps2f lrNearLimit = lrRadius;', '''if (b3tour::player_blast && p2==0) {
        lrRadius *= b3tour::radius;
        lrStrength *= b3tour::rate(b3tour::Blast);
    }
    ps2f lrNearLimit = lrRadius;''',1)])
unit('StartRaceCarCrashing__22CB3CrashActionDirectorFP17CB3RaceCarPhysicsiP1_46338202',[
    ('if (pair) {','''const float hit03 = !local && !b && hud->field_1914==1 ? b3tour::rate(b3tour::Impact) : 1.f;
    if (pair) {''',1),
    (', 0, f);',', 0, f * hit03);',8),
    ('car, dir, 0, GtMath::Min','car, dir, 0, hit03 * GtMath::Min',1)])
unit('GetCrashingDrivingControls__19CB3PlayerCarPhysicsFv',[
    ('self->field_1530 < 5.0f || lBreaker','self->field_1530 < 5.0f || lBreaker || b3tour::flag(b3tour::Hold)',2),
    ('if (lGo) {','if (lGo) {\n    const float steering03 = b3tour::rate(b3tour::Steering);',1),
    ('lAxis * 0.25f','lAxis * (0.25f * steering03)',1),
    ('lAxis * 0.15f','lAxis * (0.15f * steering03)',1),
    ('lrAngle = GtMath::Min','lrMax *= steering03;\n        lrAngle = GtMath::Min',1)])
unit('Update__22CB3CrashActionDirectorFf',[
    ('        t -= dt;','''        t -= dt;
        // Let the stock fade and ClearCrashingBodies run. No early return from cleanup.
        if (!crashMode && j==0 && car->field_1914==0) {
            if (b3tour::flag(b3tour::Recover)) {
                field_12C[j].field_8=2.f;
                t=0.f;
            } else if (b3tour::flag(b3tour::Hold) && t<0.6f &&
                (*b3host::pcast<unsigned char>(b3host::pcast<char>(phys)+0x13FC)&4)) {
                t=0.6f;
            }
        }''',1)])
