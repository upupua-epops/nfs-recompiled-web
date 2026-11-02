#include "../experiments/modern-glide3/race_clock.h"
#include "../experiments/modern-glide3/race_scheduler_audit.h"
#include "../experiments/modern-glide3/race_graphics_config.h"
#include <cassert>
#include <cstdio>
using namespace driver_glide3;
static RaceClockSample at(double ms,uint32_t ticks){return {ms,1,0,ticks,ticks/2,ticks,0,ticks,123,0};}
static void speed(unsigned ticks,double ratio){RaceClock c;for(unsigned i=0;i<=640;++i)c.sample(at(i*1000./64,i*ticks));assert(std::abs(c.total.simulationTicks/64/(c.total.realMs/1000)-ratio)<1e-10);assert(c.total.updates==640*ticks);}
int main(){
 assert(raceClockReason(true,true,true,false,false,0,true)==0);
 assert(raceClockReason(false,true,true,false,false,0,true)==1);
 assert(raceClockReason(true,true,false,false,false,0,true)==2);
 assert(raceClockReason(true,true,true,true,false,0,true)==3);
 assert(raceClockReason(true,false,true,false,false,0,true)==4);
 assert(raceClockReason(true,true,true,false,true,0,true)==5);
 assert(raceClockReason(true,true,true,false,false,2,true)==6);
 assert(raceClockReason(true,true,true,false,false,0,false)==7);
 speed(1,1);speed(2,2);
 RaceClock half;for(unsigned i=0;i<=640;++i)half.sample(at(i*1000./32,i));assert(half.total.simulationTicks/64/(half.total.realMs/1000)==.5);
 RaceClock c;c.sample(at(0,0));c.sample(at(1000,64));auto p=at(2000,128);p.reason=3;c.sample(p);c.sample(at(3000,192));c.sample(at(4000,256));assert(c.total.realMs==2000 && c.total.simulationTicks==128 && c.total.excluded[3]==2);
 auto lap=at(5000,320);lap.lap=1;lap.lapTicks=0;c.sample(lap);assert(c.total.laps==1 && c.total.realMs==2000);
 auto restart=at(6000,0);restart.session=2;c.sample(restart);assert(c.total.resets==1);
 RaceClock hidden;hidden.sample(at(0,0));auto h=at(1000,64);h.visibility=2;hidden.sample(h);assert(hidden.total.gaps==1 && hidden.total.realMs==0);
 RaceClock suspended;suspended.sample(at(0,0));suspended.sample(at(9000,576));assert(suspended.total.gaps==1 && suspended.total.realMs==0);
 RaceClock wrap;wrap.sample(at(0,0xfffffff0));wrap.sample(at(1000,48));assert(wrap.total.resets==1 && wrap.total.realMs==0);
 RaceClock separate;
 for(unsigned i=0;i<=128;++i){auto s=at(i*1000./128,i/2);s.updates=i/2;s.presents=i;separate.sample(s);}
 assert(separate.total.realMs==1000 && separate.total.simulationTicks==64 && separate.total.updates==64 && separate.total.presents==128);
 assert(separate.total.maxIntervalMs<8);
 for(unsigned reason=1;reason<8;++reason){RaceClock excluded;auto a=at(0,0);a.reason=reason;excluded.sample(a);a.now=1000;excluded.sample(a);assert(excluded.total.realMs==0 && excluded.total.excluded[reason]==1);}
 auto window=c.takeWindow();assert(window.realMs==0 && c.window.realMs==0 && c.total.realMs==2000);
 RaceClock quality;quality.sample(at(0,0));quality.sample(at(1000,64));
 auto changed=at(2000,96);changed.configuration=1;quality.sample(changed);
 assert(quality.total.configurations==1 && quality.window.realMs==0 && quality.total.realMs==1000);
 changed=at(3000,128);changed.configuration=1;quality.sample(changed);
 assert(quality.window.realMs==1000 && quality.window.simulationTicks==32); // High can genuinely run at half speed; no masking.
 RaceClock modes;auto mode=at(0,0);mode.configuration=1;modes.sample(mode);mode=at(1000,64);mode.configuration=1;modes.sample(mode);
 auto original=RaceGraphicsConfig::read([](uint32_t address){return address==0x6fd1e4?640u:address==0x6fd1e8?480u:0u;},640,480);
 auto hd=original;hd.width=hd.values[16]=1280;hd.height=hd.values[17]=720;assert(hd!=original);
 mode=at(2000,128);mode.configuration=2;modes.sample(mode);assert(modes.window.realMs==0 && modes.total.realMs==1000);
 mode=at(3000,192);mode.configuration=2;modes.sample(mode);assert(modes.window.realMs==1000 && modes.window.simulationTicks==64);
 mode=at(4000,256);mode.configuration=3;modes.sample(mode);assert(modes.window.realMs==0 && modes.total.realMs==2000);
 SchedulerAudit audit;SchedulerSample n;n.counts={0,10,40,20,5,100};n.updates=100;n.presents=100;n.target=100;n.cursor=100;
 n.hostTicks=1000;n.deadline=990;audit.sample(n);
 n.counts={1,11,44,22,6,101};n.updates=101;n.presents=101;n.inputConsumed=8;n.hostTicks=1010;n.deadline=980;audit.sample(n);
 n.counts[5]=103;n.updates=103;++n.presents;audit.sample(n);
 assert(audit.total.advances[0]==1 && audit.total.advances[5]==3 && audit.total.clockHookMismatches==0);
 assert(audit.total.updatesPerSwap[2]==1 && audit.total.maxInputBacklog==3 && audit.total.maxDeadlineDebtMs==30);
 ++n.counts[5];audit.sample(n);assert(audit.total.clockHookMismatches==1);
 audit.resync(17);assert(audit.total.inputResyncs==1 && audit.total.maxResyncGap==17);
 audit.pause();n.counts[5]+=100;n.updates+=100;audit.sample(n);assert(audit.total.advances[5]==4); // no counting across pause
 auto before=audit.total.advances[0];n.counts[0]=0;audit.sample(n);assert(audit.total.counterResets==1 && audit.total.advances[0]==before);
 std::puts("GLIDE3-RACE-CLOCK-PASS: normal/double/half, pauses, countdown/load/menu/hidden/finish, lap/reset/wrap, suspension, window totals");
}
