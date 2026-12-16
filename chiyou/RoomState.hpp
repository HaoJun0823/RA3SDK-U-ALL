// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <cstring>
namespace cy {
struct Choice {
    int faction=-1,team=-1,spot=-1,color=-1;
    bool valid(int places)const{
        return faction>=-1&&faction<=65535&&team>=-1&&team<=2&&spot>=-1&&spot<places&&color>=-1&&color<16;
    }
    bool compatible(const Choice& other)const{
        return (spot<0||spot!=other.spot)&&(color<0||color!=other.color);
    }
    void encode(uint32_t* p)const{p[0]=faction;p[1]=team;p[2]=spot;p[3]=color;}
    static Choice read(const uint32_t* p){return {int(p[0]),int(p[1]),int(p[2]),int(p[3])};}
};
struct Rules {
    uint32_t map=0,identity=0;
    int places=2,speed=30,cash=10000,crates=0,voip=0,commentary=0,campaign=0;
    bool valid()const{
        return places>=2&&places<=6&&speed>=0&&speed<=1000&&cash>=0&&cash<=1000000&&
          unsigned(crates)<=1&&unsigned(voip)<=1&&unsigned(commentary)<=1&&unsigned(campaign)<=1;
    }
    void encode(uint32_t* p)const{
        p[0]=map;p[1]=identity;p[2]=places;p[3]=speed;p[4]=cash;p[5]=crates;p[6]=voip;p[7]=commentary;p[8]=campaign;
    }
    static Rules read(const uint32_t* p){
        return {p[0],p[1],int(p[2]),int(p[3]),int(p[4]),int(p[5]),int(p[6]),int(p[7]),int(p[8])};
    }
};
struct Setup {
    Rules rules;
    Choice player[3];
    bool valid()const{
        return rules.valid()&&player[0].valid(rules.places)&&player[1].valid(rules.places)&&player[2].valid(rules.places)&&player[0].compatible(player[1])&&player[0].compatible(player[2])&&player[1].compatible(player[2]);
    }
    bool operator==(const Setup& b)const{
        static_assert(sizeof(Setup)==21*sizeof(int),"fixed fields");
        return !memcmp(this,&b,sizeof(b));
    }
};

// Keep the preflight and final recheck on the same set of human seats.
template<class ReadSlot>
static bool readAllSeats(Setup& snapshot,const Setup& requested,int randomTemplate,ReadSlot readSlot){
    for(unsigned i=0;i<sizeof(snapshot.player)/sizeof(snapshot.player[0]);++i){
        auto& out=snapshot.player[i];
        if(!readSlot(i,out))return false;
        if(requested.player[i].faction==-1&&out.faction==randomTemplate)out.faction=-1;
    }
    return snapshot.valid();
}
}
