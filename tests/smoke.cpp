#include "mitab_capi.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
static void require(bool ok,const char* what) {
    if (!ok) { std::cerr << what << ": " << mitab_c_getlasterrormsg() << "\n"; std::exit(1); }
}
static void ring(mitab_feature f,int part,double a,double b,double c,double d){
    double x[]={a,c,c,a,a}, y[]={b,b,d,d,b};
    mitab_c_set_points(f,part,5,x,y);
}
static void test(const std::filesystem::path& fn, const char* fmt, const char* coordsys){
    auto path=fn.string();
    auto h=mitab_c_create(path.c_str(),fmt,coordsys,100,-100,100,-100);
    require(h!=nullptr,"create");
    require(mitab_c_set_charset(h,"WindowsCyrillic")==0,"charset");
    require(mitab_c_add_field(h,"NAME",TABFT_Char,40,0,0,0)==0,"add field");
    require(mitab_c_add_field(h,"NUM",TABFT_Integer,0,0,0,0)==1,"integer field");
    auto p=mitab_c_create_feature(h,TABFC_Point);
    require(p!=nullptr,"point");
    double x=1.25,y=2.5;
    mitab_c_set_points(p,0,1,&x,&y);
    mitab_c_set_field(p,0,u8"Точка ё");
    mitab_c_set_field(p,1,"42");
    require(mitab_c_write_feature(h,p)==1,"write point");
    mitab_c_destroy_feature(p);
    p=mitab_c_create_feature(h,TABFC_Region);
    ring(p,0,0,0,10,10);
    ring(p,1,2,2,4,4);
    ring(p,0,20,20,30,30);
    ring(p,3,22,22,24,24);
    mitab_c_set_field(p,0,"region");
    require(mitab_c_get_parts(p)==4,"four rings before write");
    require(mitab_c_write_feature(h,p)==1,"write region");
    mitab_c_destroy_feature(p);
    p=mitab_c_create_feature(h,TABFC_Text);
    mitab_c_set_points(p,0,1,&x,&y);
    mitab_c_set_text(p,u8"Текст ё");
    mitab_c_set_text_display(p,0,1,3,0,0xffffff,TABTJ_Left,TABTS_Single,TABTL_NoLine);
    require(mitab_c_write_feature(h,p)==1,"write text");
    mitab_c_destroy_feature(p);
    mitab_c_close(h);
    h=mitab_c_open(path.c_str());
    require(h!=nullptr,"open");
    require(mitab_c_get_feature_count(h)==3,"feature count");
    double xmin=0,ymin=0,xmax=0,ymax=0;
    if (std::strcmp(fmt,"tab")==0) {
        require(mitab_c_get_bounds(h,&xmin,&ymin,&xmax,&ymax)==0,"bounds");
        require(xmin<=-99.99 && ymin<=-99.99 && xmax>=99.99 && ymax>=99.99,"storage bounds");
        require(mitab_c_get_extent(h,&xmin,&ymin,&xmax,&ymax)==0,"fast extent");
        require(xmin>=-1 && ymin>=-1 && xmax>=29.99 && ymax>=29.99 && xmax<100 && ymax<100,"data extent");
    }
    int id=mitab_c_next_feature_id(h,-1);
    for(int n=0;n<3;++n){
        require(id>=0,"next id");
        p=mitab_c_read_feature(h,id);
        require(p!=nullptr,"read");
        if(n==0){
            require(mitab_c_get_type(p)==TABFC_Point,"point type");
            require(mitab_c_get_feature_extent(p,&xmin,&ymin,&xmax,&ymax)==0,"point extent");
            require(std::abs(xmin-x)<1e-5 && std::abs(xmax-x)<1e-5 && std::abs(ymin-y)<1e-5 && std::abs(ymax-y)<1e-5,"point envelope");
            require(std::abs(mitab_c_get_vertex_x(p,0,0)-x)<1e-5,"x");
            require(std::abs(mitab_c_get_vertex_y(p,0,0)-y)<1e-5,"y");
            require(mitab_c_get_field_as_double(p,1)==42,"integer value");
            require(std::strcmp(mitab_c_get_field_as_string(p,0),u8"Точка ё")==0,"string value");
            require(mitab_c_write_feature(h,p)==0,"read-only write rejected");
        }else if(n==1){
            require(mitab_c_get_type(p)==TABFC_Region,"region type");
            require(mitab_c_get_parts(p)==4,"four rings after read");
            int holes=0;
            for(int i=0;i<4;++i){holes+=mitab_c_is_interior_ring(p,i);require(mitab_c_get_vertex_count(p,i)==5,"ring vertices");}
            require(holes==2,"two interior rings");
        }else {
            require(mitab_c_get_type(p)==TABFC_Text,"text type");
            require(std::strcmp(mitab_c_get_text(p),u8"Текст ё")==0,"text");
        }
        mitab_c_destroy_feature(p);
        id=mitab_c_next_feature_id(h,id);
    }
    require(id==-1,"end of iteration");
    const char* cs=mitab_c_get_mif_coordsys(h);
    require(cs!=nullptr,"coordsys");
    std::cout << fmt << ": " << cs << "; 3 features round-trip OK\n";
    mitab_c_close(h);
}
int main(int argc,char** argv){
    require(argc==2,"argument: output directory");
    std::filesystem::create_directories(argv[1]);
    std::filesystem::path dir=argv[1];
    test(dir/"test.tab","tab","Earth Projection 1, 104");
    test(dir/"test.mif","mif","NonEarth Units \"m\"");
    return 0;
}
