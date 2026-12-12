#include "mitab_capi.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <cstdlib>
#include <string>
namespace fs = std::filesystem;
static void check(bool ok, const char* msg) {
    if (!ok) { std::cerr << msg << ": " << mitab_c_getlasterrormsg() << '\n'; std::exit(1); }
}
static void equal(const char* actual, const char* expected, const char* msg) {
    if (!actual || std::string(actual) != expected) {
        std::cerr << msg << " expected: " << expected << " actual: " << (actual ? actual : "<null>") << '\n';
        std::exit(1);
    }
}
static const char* field = u8"\u0401\u0436";
static const char* values[] = {u8"\u0401\u0451\u0415\u0435", u8"\u0421\u0435\u043c\u0451\u043d", u8"\u0411\u0435\u0440\u0451\u0437\u0430"};
static const char* updated = u8"\u0451\u0401\u0435\u0415";
static void bytes(const fs::path& path, const std::string& expected) {
    std::ifstream in(path, std::ios::binary);
    check(bool(in), "open physical file");
    std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    check(data.find(expected) != std::string::npos, "CP1251 byte sequence missing");
}
static void read(const std::string& path, bool edited) {
    auto h = mitab_c_open(path.c_str()); check(h != nullptr, "open");
    equal(mitab_c_get_field_name(h, 0), field, "field name");
    check(mitab_c_get_feature_count(h) == 3, "count");
    int id = -1;
    for (int i=0; i<3; ++i) {
        id = mitab_c_next_feature_id(h,id); check(id >= 0,"id");
        auto f = mitab_c_read_feature(h,id); check(f != nullptr,"read");
        equal(mitab_c_get_field_as_string(f,0), edited && i==0 ? updated : values[i], "attribute");
        check(mitab_c_get_type(f)==TABFC_Text,"text type");
        equal(mitab_c_get_text(f),values[i],"geometry text");
        mitab_c_destroy_feature(f);
    }
    check(mitab_c_next_feature_id(h,id)==-1,"EOF");
    mitab_c_close(h);
}
int main(int argc,char** argv) {
    if (argc != 3) return 2;
    const std::string fmt=argv[2];
    if (fmt!="tab" && fmt!="mif") return 2;
    fs::path dir=fs::path(argv[1])/fmt; fs::create_directories(dir);
    auto file=dir/("encoding."+fmt); auto path=file.string();
    auto h=mitab_c_create(path.c_str(),fmt.c_str(),"NonEarth Units \"m\"",100,-100,100,-100);
    check(h != nullptr,"create");
    check(mitab_c_set_charset(h,"WindowsCyrillic")==0,"charset");
    check(mitab_c_add_field(h,field,TABFT_Char,80,0,0,0)==0,"add field");
    for(int i=0;i<3;++i) {
        auto f=mitab_c_create_feature(h,TABFC_Text); check(f != nullptr,"create feature");
        double x=i+1,y=i+2;
        mitab_c_set_points(f,0,1,&x,&y);
        mitab_c_set_field(f,0,values[i]); mitab_c_set_text(f,values[i]);
        mitab_c_set_text_display(f,0,1,3,0,0xffffff,TABTJ_Left,TABTS_Single,TABTL_NoLine);
        check(mitab_c_write_feature(h,f)==1,"write"); mitab_c_destroy_feature(f);
    }
    mitab_c_close(h);
    read(path,false);
    auto attrs=file; attrs.replace_extension(fmt=="tab"?".dat":".mid");
    bytes(attrs,"\xA8\xB8\xC5\xE5");
    auto geom=file; if(fmt=="tab") geom.replace_extension(".map");
    bytes(geom,"\xA8\xB8\xC5\xE5");
    if(fmt=="tab") {
        h=mitab_c_open_update(path.c_str()); check(h != nullptr,"open update");
        int id=mitab_c_next_feature_id(h,-1); check(id>=0,"update id");
        auto f=mitab_c_read_feature(h,id); check(f != nullptr,"read update");
        mitab_c_set_field(f,0,updated);
        check(mitab_c_update_feature(h,id,f)==1,"update"); mitab_c_destroy_feature(f);
        check(mitab_c_flush(h)==1,"flush"); mitab_c_close(h);
        read(path,true); bytes(attrs,"\xB8\xA8\xE5\xC5");
    }
    std::cout << fmt << " CP1251 encoding checks passed\n";
}
