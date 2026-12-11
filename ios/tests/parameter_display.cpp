#include "../Engine/MiniLegendBridge.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include <limits>
#include <set>
#include <string>
int main(){
    auto* s=ml_create();assert(s);
    std::set<std::string> ids;
    int exposed=0,internal=0,checks=0;
    char text[256];
    for(int i=0;i<ml_parameter_count(s);++i){
        if(!ml_parameter_persistent(s,i))continue;
        assert(ids.insert(ml_parameter_id(s,i)).second);
        if(ml_parameter_automatable(s,i))++exposed;else ++internal;
        const float initial=ml_get_normalized(s,i);
        for(float n:{0.f,.25f,.5f,.75f,1.f}){
            assert(ml_parameter_display(s,i,n,text,sizeof(text)));
            assert(std::strlen(text)>0);
            assert(ml_get_normalized(s,i)==initial);
            ++checks;
        }
        const std::string id=ml_parameter_id(s,i);
        if(id=="cut"){
            assert(ml_parameter_display(s,i,0,text,sizeof(text)));
            assert(std::string(text)=="20.0 Hz");
            assert(ml_parameter_display(s,i,.5f,text,sizeof(text)));
            assert(std::string(text)=="600.0 Hz");
            assert(ml_parameter_display(s,i,1,text,sizeof(text)));
            assert(std::string(text)=="18000.0 Hz");
        }
        if(id=="volume"){
            assert(ml_parameter_display(s,i,.5f,text,sizeof(text)));
            assert(std::string(text)=="-24.0 dB");
        }
        if(id=="arplen"){
            assert(ml_parameter_display(s,i,1,text,sizeof(text)));
            assert(std::string(text)=="32 pas");
        }
        if(id=="w1"){
            assert(ml_parameter_display(s,i,0,text,sizeof(text)));
            assert(std::string(text)=="Triangle");
        }
    }
    assert(exposed==424&&internal==27&&checks==2255);
    assert(!ml_parameter_display(s,-1,.5f,text,sizeof(text)));
    assert(!ml_parameter_display(s,0,std::numeric_limits<float>::quiet_NaN(),text,sizeof(text)));
    assert(!ml_parameter_display(s,0,1.1f,text,sizeof(text)));
    assert(!ml_parameter_display(s,0,.5f,text,1));
    ml_destroy(s);
    std::cout<<"PASS parameter display: "<<exposed<<" exposed + "<<internal<<" internal, "<<checks<<" format checks\n";
}
