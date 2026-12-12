#include "mitab_capi.h"
#include <chrono>
#include <iostream>
#include <algorithm>
#include <vector>
#include <string>
#include <cstdint>
int main(int argc,char** argv) {
 if(argc!=2){std::cerr<<"Usage: mitab_benchmark file.tab\n";return 1;}
 using clock=std::chrono::steady_clock;
 std::uint64_t expectedCount=0,expectedSum=0;
 for(int full=0;full<2;++full){
  std::vector<double> times[3];
  for(int repeat=-1;repeat<7;++repeat) for(int j=0;j<3;++j){
   int mode=(j+repeat+3)%3;
   auto h=mitab_c_open(argv[1]); if(!h)return 2;
   int id=-1; std::uint64_t count=0,sum=0; int fields=mitab_c_get_field_count(h);
   auto start=clock::now();
   while(true){
    mitab_feature f;
    if(mode==2) f=mitab_c_next_feature_ref(h,&id);
    else {id=mitab_c_next_feature_id(h,id); if(id<0)break; f=mode==0?mitab_c_read_feature(h,id):mitab_c_read_feature_ref(h,id);}
    if(!f){if(id>=0)return 3;break;}
    ++count;sum+=static_cast<unsigned>(id);sum+=mitab_c_get_type(f);
    if(full){for(int k=0;k<fields;++k){auto p=mitab_c_get_field_as_string(f,k);if(p)while(*p)sum=sum*31+static_cast<unsigned char>(*p++);}
     for(int p=0;p<mitab_c_get_parts(f);++p)for(int v=0;v<mitab_c_get_vertex_count(f,p);++v){double x=mitab_c_get_vertex_x(f,p,v),y=mitab_c_get_vertex_y(f,p,v);unsigned char *a=reinterpret_cast<unsigned char*>(&x),*b=reinterpret_cast<unsigned char*>(&y);for(unsigned i=0;i<sizeof(double);++i)sum=sum*31+a[i]+b[i];}}
    if(mode==0)mitab_c_destroy_feature(f);
   }
   double ms=std::chrono::duration<double,std::milli>(clock::now()-start).count();mitab_c_close(h);
   if(!count)return 4;
   if(repeat==-1&&j==0){expectedCount=count;expectedSum=sum;}else if(count!=expectedCount||sum!=expectedSum){std::cerr<<"Mismatch\n";return 5;}
   if(repeat>=0)times[mode].push_back(ms);
  }
  for(int m=0;m<3;++m){std::sort(times[m].begin(),times[m].end());std::cout<<(full?"full":"navigation")<<','<<m<<','<<expectedCount<<','<<times[m][3]<<','<<times[0][3]/times[m][3]<<'\n';}
 }
}
