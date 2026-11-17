// The ADVENTURE version: the anime partners, raised the V-Pet way.
//
// It is the first version whose Digimon did not come off a 1997 device, so it
// is the first one whose tree was written by hand rather than copied. This
// pins what was promised for it: an egg of its own, Gatomon for a well-raised
// Salamon, a line that really runs through to the Mega, and the fail form for
// a neglected one. Every Digimon is found by NAME, not by number, so the test
// says what it means and survives a renumbering.
#include "Arduino.h"
#include "Preferences.h"
#include "pet.h"
#include "dex.h"
#include "noart.h"
#include <cstdio>
#include <cstring>
#ifndef TAMA_NATIVE_TEST
uint32_t g_seed = 88;
FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0, g_touchY=0; volatile bool g_touchDown=false;
bool wasPressed=false;
uint32_t millis(){ return 0; }
void FakeESP::restart(){ exit(0); }
int FakeSerial::available(){ return 0; }
String FakeSerial::readStringUntil(char){ return String(""); }
void sfxPlay(uint8_t){}
#endif

static int bad=0;
static void ck(bool ok,const char*w){ printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++; }

static int16_t dexOf(const char *name) {
  for (int16_t d = 1; d <= DEX_COUNT; d++) if (!strcmp(DEX_TBL[d].name, name)) return d;
  printf("      no Digimon called %s\n", name);
  return 0;
}

static Pet *fresh(int16_t dex, uint8_t lvl) {
  static Pet p;
  p.begin();
  p.dbgHatchAs(dex, false);
  p.ageMinutes = (uint32_t)(lvl - 1) * MINUTES_PER_LEVEL;
  p.fullness = p.joy = p.energy = p.hygiene = 100;
  p.careMistakes = 0; p.wins = 0;
  p.trAtk = p.trDef = p.trSpe = 0;
  return &p;
}

int main(){
  gRegionArt = 0xFFFF;

  int adv = -1;
  for (int r = 0; r < REGION_COUNT; r++) if (!strcmp(REGIONS[r].name, "ADVENTURE")) adv = r;
  ck(adv >= 0 && adv != REGION_ALL, "there is an ADVENTURE version");
  if (adv < 0) { printf("FAILURES\n"); return 1; }
  const RegionInfo &rg = REGIONS[adv];

  const int16_t yukimi = dexOf("YUKIMIBOTAMON"), nyaro = dexOf("NYAROMON"),
    salamon = dexOf("SALAMON"), gomamon = dexOf("GOMAMON"), gatomon = dexOf("GATOMON"),
    gekomon = dexOf("GEKOMON"), angewomon = dexOf("ANGEWOMON"), magna = dexOf("MAGNADRAMON"),
    ikkaku = dexOf("IKKAKUMON"), zudomon = dexOf("ZUDOMON"), vikemon = dexOf("VIKEMON");

  ck(rg.starterCount == 1 && rg.starters[0] == yukimi && regionHatchable(adv),
     "its Digi-Egg hatches YUKIMIBOTAMON");
  bool inside = true;
  for (int16_t d : {yukimi, nyaro, salamon, gomamon, gatomon, gekomon, angewomon, magna,
                    ikkaku, zudomon, vikemon})
    if (d < rg.lo || d > rg.hi) inside = false;
  ck(inside, "and every one of its Digimon is in its own dex block");
  bool drawable = true;
  for (int16_t d = rg.lo; d <= rg.hi; d++) if (!speciesHasArt(d)) drawable = false;
  ck(drawable, "every one has a sprite, so none is barred from hatching or the wild");

  // the line that was asked for, step by step, with the conditions that open it
  {
    Pet *p = fresh(yukimi, 2);
    ck(p->canEvolveNow() && p->digiTarget() == nyaro, "YUKIMIBOTAMON grows into NYAROMON");
    p = fresh(nyaro, 7);
    ck(p->digiTarget() == salamon, "a NYAROMON with no care mistakes becomes SALAMON");
    p->careMistakes = 4;
    ck(p->digiTarget() == gomamon, "and a neglected one GOMAMON");

    p = fresh(salamon, 25);
    p->trAtk = 30; p->trDef = 15;
    ck(p->digiTarget() == gatomon, "a well raised, trained SALAMON becomes GATOMON");
    p->careMistakes = 9;
    ck(p->digiTarget() == gekomon, "a neglected one becomes GEKOMON, the fail form");

    p = fresh(gomamon, 25);
    p->trAtk = 30; p->trDef = 15;
    ck(p->digiTarget() == ikkaku, "a well raised, trained GOMAMON becomes IKKAKUMON");
  }

  // ...and on to the end, behind the same win counts as every other version
  {
    Pet *p = fresh(gatomon, 49);
    ck(p->digiTarget() == 0, "a GATOMON with no wins stays a GATOMON");
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    ck(p->canEvolveNow() && p->digiTarget() == angewomon, "with its wins it becomes ANGEWOMON");
    p->evolve();
    ck(p->speciesId == angewomon && DEX_TBL[angewomon].evolvesTo == magna,
       "and ANGEWOMON leads on to MAGNADRAMON");
    ck(DEX_TBL[ikkaku].evolvesTo == zudomon && DEX_TBL[zudomon].evolvesTo == vikemon,
       "the GOMAMON line runs IKKAKUMON, ZUDOMON, VIKEMON");
    ck(DEX_TBL[magna].stage == 5 && DEX_TBL[vikemon].stage == 5, "both lines end at a Mega");
  }

  // nothing of it leaks into the 1997 versions' trees
  {
    bool contained = true;
    for (int i = 0; i < EVO_COUNT; i++) {
      bool from = EVO_TBL[i].from >= rg.lo && EVO_TBL[i].from <= rg.hi;
      bool to = EVO_TBL[i].to >= rg.lo && EVO_TBL[i].to <= rg.hi;
      if (from != to) contained = false;
    }
    ck(contained, "no branch crosses between ADVENTURE and another version");
  }

  printf("%s\n", bad ? "FAILURES" : "the Adventure partners grow up the way they should");
  return bad ? 1 : 0;
}
