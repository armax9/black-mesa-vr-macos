#pragma once
#include <cmath>
namespace bmvr56 {
template<class F> bool center(F &a,F &b){
    float wide=0,tall=0;
    for(const auto *v:{&a,&b}){
        if(!(v->angleLeft<-.001f && v->angleRight>.001f && v->angleDown<-.001f && v->angleUp>.001f))return false;
        wide=fmaxf(wide,fmaxf(-v->angleLeft,v->angleRight));
        tall=fmaxf(tall,fmaxf(-v->angleDown,v->angleUp));
    }
    if(wide>=1.570796f || tall>=1.570796f)return false;
    a.angleLeft=-wide;a.angleRight=wide;a.angleDown=-tall;a.angleUp=tall;
    b=a;return true;
}
}
