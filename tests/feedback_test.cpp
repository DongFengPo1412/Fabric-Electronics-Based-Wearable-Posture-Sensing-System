#include "posture_logic.h"
extern "C" int run_tests() {
    if(!Posture::IsAbnormal(31,0)||!Posture::IsAbnormal(0,36))return 1;
    if(Posture::IsAbnormal(30,35))return 2;
    Posture::Feedback pwm;
    for(unsigned t=0;t<1000;t+=25)if(pwm.Update(t,true,false)!=1023)return 3;
    for(unsigned t=1000;t<100000;t+=25){int value=pwm.Update(t,false,true);if(value<0||value>1023)return 4;}
    pwm.Update(100000,true,true);
    int previous=1023,edges=0;
    for(unsigned t=100050;t<=101000;t+=50){int value=pwm.Update(t,true,true);if(value!=previous)++edges;previous=value;}
    if(edges!=20)return 5;
    if(pwm.Update(101001,false,true)!=1023||pwm.Update(101026,false,true)!=1018)return 6;
    Posture::Feedback wrap;wrap.Update(0xfffffff0U,false,true);
    if(wrap.Update(0x00000009U,false,true)!=1018)return 7;
    // Alternate across 30 degrees faster than either LED update interval.
    Posture::Feedback jitter;
    int visible=0;
    for(unsigned i=0;i<300;++i){
        bool alert=Posture::IsAbnormal(i%2 ? -30.003f : -29.997f,0);
        if(jitter.Update(i*10,alert,true)!=1023)++visible;
    }
    if(!visible)return 8;
    if(jitter.Update(3000,true,false)!=1023 || jitter.Update(3010,true,true)!=1023)return 9;
    if(jitter.Update(3060,true,true)!=0 || jitter.Update(3061,false,true)!=0 ||
       jitter.Update(3085,false,true)!=5)return 10;
    if(jitter.Update(3086,false,false)!=1023)return 11;
    Posture::InvalidSamples samples;
    if(samples.RetryDue(0, false) || samples.RetryDue(1999, false))return 12;
    if(samples.RetryDue(2000, true) || samples.RetryDue(2001, false))return 13;
    if(samples.RetryDue(4000, false) || !samples.RetryDue(4001, false))return 14;
    if(samples.RetryDue(4002, false) || samples.RetryDue(6001, false))return 15;
    samples.Reset(); // A short read starts its own retry interval.
    if(samples.RetryDue(6002, false))return 16;
    samples.Reset();
    if(samples.RetryDue(0xfffffff0u, false) || !samples.RetryDue(1984, false))return 17;
    return 0;
}
