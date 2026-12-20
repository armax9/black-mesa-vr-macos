#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>
// HalfRatePacer and UpdateHalfRatePacing from Black Mesa VR c29e4ec.
// Single-threaded publication. Source uses a VR-only cap instead of the
// asynchronous Windows helper's wait for the next pose.
namespace bmvr49 {
struct Pacer {
 bool half=false;
    struct HalfRatePacer
    {
        double windowStartMs = 0.0, sum = 0.0;
        uint32_t n = 0;
        int slowWindows = 0;
        bool probing = false;
        double probeSettleUntilMs = 0.0, nextProbeMs = 0.0, probeDelayMs = 5000.0;
        uint32_t locks = 0, probesFailed = 0;
    };
    HalfRatePacer m_HalfRatePacer;
void update(double now, double dt, int hz, bool enabled)
{
    HalfRatePacer& p = m_HalfRatePacer;
    if (!enabled)
    {
        half=false;
        if (p.locks || p.n || p.probing)
            p = HalfRatePacer{};
        return;
    }
    const double tick = 1000.0 / (hz >= 60 ? hz : 90);
    // Lock below ~89 % of the headset rate (80 fps on 90 Hz); a probe has to
    // reach that again to unlock.
    const double slowMs = tick * 1.125;
    if (dt > 250.0)
    {
        // Load / pause: start over at full rate.
        half=false;
        p.windowStartMs = now;
        p.sum = 0.0;
        p.n = 0;
        p.slowWindows = 0;
        p.probing = false;
        p.probeDelayMs = 5000.0;
        return;
    }
    if (now < p.probeSettleUntilMs || p.windowStartMs <= 0.0)
    {
        p.windowStartMs = now;
        p.sum = 0.0;
        p.n = 0;
        return;
    }
    p.sum += dt;
    ++p.n;
    if (now - p.windowStartMs < 500.0 || p.n < 10)
        return;
    const double avg = p.sum / p.n;
    p.windowStartMs = now;
    p.sum = 0.0;
    p.n = 0;
    if (!half)
    {
        if (p.probing)
        {
            // Half a second at full rate after a lock: keep it or lock again.
            p.probing = false;
            if (avg > slowMs)
            {
                half=true;
                ++p.probesFailed;
                p.probeDelayMs = (std::min)(p.probeDelayMs * 2.0, 20000.0);
                p.nextProbeMs = now + p.probeDelayMs;
            }
            else
            {
                p.probesFailed = 0;
                p.probeDelayMs = 5000.0;
            }
            return;
        }
        p.slowWindows = avg > slowMs ? p.slowWindows + 1 : 0;
        if (p.slowWindows >= 2)
        {
            p.slowWindows = 0;
            half=true;
            ++p.locks;
            p.nextProbeMs = now + p.probeDelayMs;
        }
        return;
    }
    if (now >= p.nextProbeMs)
    {
        half=false;
        p.probing = true;
        p.probeSettleUntilMs = now + 150.0;
    }
}


 int stable=0,pending=0,streak=0;
 double previous=0;
 static int hzFor(int64_t period){
  if(period<=0)return 0;
  double hz=1e9/period;
  return hz>=59.5&&hz<=240.5 ? int(std::round(hz)):0;
 }
 int publish(double now,int64_t period,int mode,bool enabled){
  const int hz=hzFor(period);
  if(!hz){*this=Pacer{};return 0;}
  if(hz!=pending){pending=hz;streak=0;}
  // Transient predicted-period changes must not halve the target twice.
  if(streak<8)++streak;
  if(streak>=8 && stable!=hz){
   stable=hz;half=false;m_HalfRatePacer={};previous=0;
  }
  double dt=now-previous;
  if(previous>0 && dt>0 && stable)update(now,dt,stable,enabled);
  previous=now;
  if(!stable)return 0;
  return half?stable/2:mode==1?stable+10:mode==2?stable*2:0;
 }
};
}
