#include "mitab_capi.h"
#include <filesystem>
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <cmath>
static void check(bool b,const char* s){if(!b){std::cerr<<s<<": "<<mitab_c_getlasterrormsg()<<'\n';std::exit(1);}}
int main(int argc,char** argv){
 if(argc!=2)return 1;
 std::filesystem::create_directories(argv[1]);auto path=(std::filesystem::path(argv[1])/"edit.tab").string();
 auto h=mitab_c_create(path.c_str(),"tab","NonEarth Units \"m\"",100,-100,100,-100);check(h,"create");
 check(mitab_c_add_field(h,"NAME",TABFT_Char,40,0,0,0)==0,"field");
 for(int i=0;i<2;++i){auto f=mitab_c_create_feature(h,TABFC_Point);check(f,"feature");double x=i+1,y=i+2;mitab_c_set_points(f,0,1,&x,&y);mitab_c_set_field(f,0,"original");check(mitab_c_write_feature(h,f)==1,"append");mitab_c_destroy_feature(f);}mitab_c_close(h);
 h=mitab_c_open_update(path.c_str());check(h,"update open");int id=mitab_c_next_feature_id(h,-1),id2=mitab_c_next_feature_id(h,id);auto f=mitab_c_read_feature(h,id);check(f,"read");mitab_c_set_field(f,0,"changed");double x=5,y=6;mitab_c_set_points(f,0,1,&x,&y);check(mitab_c_update_feature(h,id,f)==1,"update");mitab_c_destroy_feature(f);check(mitab_c_delete_feature(h,id2)==1,"delete");check(mitab_c_flush(h)==1,"flush");mitab_c_close(h);
 h=mitab_c_open(path.c_str());check(h,"reopen");int cursor=-1;f=mitab_c_next_feature_ref(h,&cursor);check(f&&cursor==id,"borrowed read");check(std::strcmp(mitab_c_get_field_as_string(f,0),"changed")==0,"attribute");check(std::abs(mitab_c_get_vertex_x(f,0,0)-5)<1e-5,"geometry");check(!mitab_c_next_feature_ref(h,&cursor)&&cursor==-1,"deleted and EOF");mitab_c_close(h);return 0;
}
