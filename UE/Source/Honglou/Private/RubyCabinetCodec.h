#pragma once
// Save encoding and recovery are usable by the standalone Win64 tests without
// a world, a game instance, a user profile, or an engine JSON round-trip.
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace RubyVault
{
using Text=std::string;
using View=std::string_view;
constexpr std::size_t MaxBytes=10000000;
constexpr int Format=2;
enum class Kind { Missing, Null, String, Number, Truth, Object, List };
struct Json {
    Kind Tag=Kind::Missing;
    Text String;
    double Number=0.;
    bool Truth=false;
    std::map<Text,Json,std::less<>> Object;
    std::vector<Json> List;
    Json()=default;
    explicit Json(Kind t):Tag(t){}
    Json(const char* v):Tag(Kind::String),String(v){}
    Json(Text v):Tag(Kind::String),String(std::move(v)){}
    Json(double v):Tag(Kind::Number),Number(v){}
    Json(int v):Tag(Kind::Number),Number(v){}
    Json(bool v):Tag(Kind::Truth),Truth(v){}
    Json& operator[](const Text& key) {Tag=Kind::Object;return Object[key];}
    const Json& Get(View key) const {
        static const Json Missing;
        auto it=Object.find(key);
        return it==Object.end()?Missing:it->second;
    }
    bool Has(View key) const {return Get(key).Tag!=Kind::Missing;}
    double Num(View key,double fallback=0.) const {
        const auto& x=Get(key);
        return x.Tag==Kind::Number && std::isfinite(x.Number)?x.Number:fallback;
    }
    int Int(View key,int low,int high,int fallback) const {
        return static_cast<int>(std::clamp(Num(key,fallback),double(low),double(high)));
    }
    bool Bool(View key,bool fallback=false) const {
        const auto& x=Get(key);return x.Tag==Kind::Truth?x.Truth:fallback;
    }
    void Add(Json v) {Tag=Kind::List;List.push_back(std::move(v));}
};
inline Json Array() {return Json(Kind::List);}
inline Json Object() {return Json(Kind::Object);}

class Reader
{
    View Input;
    std::size_t Offset=0,Count=0;
    char Peek() const {return Offset<Input.size()?Input[Offset]:'\0';}
    bool Take(char c) {
        if(Peek()!=c)return false;
        ++Offset;return true;
    }
    void Space() {
        while(Take(' ') || Take('\t') || Take('\r') || Take('\n')){}
    }
    bool Hex(unsigned& result) {
        result=0;
        for(int j=0;j<4;++j){
            const char c=Peek();
            unsigned n;
            if(c>='0' && c<='9')n=c-'0';
            else if(c>='A' && c<='F')n=c-'A'+10;
            else if(c>='a' && c<='f')n=c-'a'+10;
            else return false;
            ++Offset;result=result*16+n;
        }
        return true;
    }
    bool Unicode(Text& out) {
        unsigned n;
        if(!Hex(n) || !n)return false;
        if(n>=0xd800 && n<=0xdbff){
            unsigned second;
            if(!Take('\\') || !Take('u') || !Hex(second) || second<0xdc00 || second>0xdfff)return false;
            n=0x10000+((n-0xd800)<<10)+(second-0xdc00);
        }else if(n>=0xdc00 && n<=0xdfff)return false;
        auto tail=[&](unsigned k){out.push_back(char(0x80|(k&63)));};
        if(n<128)out.push_back(char(n));
        else if(n<2048){out.push_back(char(0xc0|(n>>6)));tail(n);}
        else if(n<65536){out.push_back(char(0xe0|(n>>12)));tail(n>>6);tail(n);}
        else {out.push_back(char(0xf0|(n>>18)));tail(n>>12);tail(n>>6);tail(n);}
        return true;
    }
    bool Quoted(Text& out) {
        if(!Take('"'))return false;
        while(!Take('"')){
            if(static_cast<unsigned char>(Peek())<32)return false;
            if(!Take('\\')){out.push_back(Input[Offset++]);continue;}
            if(Offset==Input.size())return false;
            char c=Input[Offset++];
            switch(c){
                case '"':case '/':case '\\':out.push_back(c);break;
                case 'n':out.push_back('\n');break;
                case 'r':out.push_back('\r');break;
                case 'b':out.push_back('\b');break;
                case 'f':out.push_back('\f');break;
                case 't':out.push_back('\t');break;
                case 'u':if(!Unicode(out))return false;break;
                default:return false;
            }
        }
        return true;
    }
    bool Digits() {
        const auto start=Offset;
        while(Peek()>='0' && Peek()<='9')++Offset;
        return Offset>start;
    }
    bool Numeric(Json& v) {
        const char* begin=Input.data()+Offset;
        Take('-');
        if(!Take('0') && !Digits())return false;
        if(Take('.') && !Digits())return false;
        if(Take('E') || Take('e')){
            if(!Take('+'))Take('-');
            if(!Digits())return false;
        }
        v.Tag=Kind::Number;
        const char* last=Input.data()+Offset;
        auto result=std::from_chars(begin,last,v.Number);
        return result.ptr==last && result.ec==std::errc{} && std::isfinite(v.Number);
    }

    bool Value(Json& v,int depth) {
        if(depth>24 || ++Count>100000)return false;
        Space();
        if(Peek()=='"'){v.Tag=Kind::String;return Quoted(v.String);}
        if(Take('{')){
            v.Tag=Kind::Object;Space();
            if(Take('}'))return true;
            do{
                Text key;Space();
                if(!Quoted(key) || v.Has(key))return false;
                Space();
                if(!Take(':') || !Value(v[key],depth+1))return false;
                Space();
            }while(Take(','));
            return Take('}');
        }
        if(Take('[')){
            v.Tag=Kind::List;Space();
            if(Take(']'))return true;
            do{
                v.List.emplace_back();
                if(!Value(v.List.back(),depth+1))return false;
                Space();
            }while(Take(','));
            return Take(']');
        }
        if(Input.substr(Offset,4)=="null"){v.Tag=Kind::Null;Offset+=4;return true;}
        if(Input.substr(Offset,4)=="true"){v=true;Offset+=4;return true;}
        if(Input.substr(Offset,5)=="false"){v=false;Offset+=5;return true;}
        return Numeric(v);
    }
public:
    explicit Reader(View v):Input(v){}
    bool Parse(Json& out) {
        if(Input.empty() || Input.size()>MaxBytes)return false;
        Json next;
        if(!Value(next,0))return false;
        Space();
        if(Offset!=Input.size())return false;
        out=std::move(next);return true;
    }
};

inline constexpr char HexDigits[]="0123456789abcdef";
inline void Quote(Text& out,View value){
    out.push_back('"');
    for(unsigned char c:value){
        if(c<32){
            out+="\\u00";
            out.push_back(HexDigits[c>>4]);out.push_back(HexDigits[c&15]);
        }else{
            if(c=='"' || c=='\\')out.push_back('\\');
            out.push_back(char(c));
        }
    }
    out.push_back('"');
}
inline bool Encode(const Json& v,Text& out) {
    if(out.size()>MaxBytes)return false;
    bool comma=false;
    switch(v.Tag){
        case Kind::Null:out+="null";break;
        case Kind::String:Quote(out,v.String);break;
        case Kind::Number:{
            if(!std::isfinite(v.Number))return false;
            char b[64];
            auto result=std::to_chars(b,b+64,v.Number,std::chars_format::general);
            if(result.ec!=std::errc{})return false;
            out.append(b,result.ptr);
            break;
        }
        case Kind::Truth:out+=v.Truth?"true":"false";break;
        case Kind::List:
            out.push_back('[');
            for(const auto& child:v.List){
                if(comma)out.push_back(',');
                comma=true;
                if(!Encode(child,out))return false;
            }
            out.push_back(']');break;
        case Kind::Object:
            out.push_back('{');
            for(const auto& kv:v.Object){
                if(comma)out.push_back(',');
                comma=true;Quote(out,kv.first);out.push_back(':');
                if(!Encode(kv.second,out))return false;
            }
            out.push_back('}');break;
        default:return false;
    }
    return out.size()<=MaxBytes;
}
inline bool Numbers(const Json& v,std::size_t least) {
    if(v.Tag!=Kind::List || v.List.size()<least)return false;
    for(const Json& a:v.List)if(a.Tag!=Kind::Number || !std::isfinite(a.Number))return false;
    return true;
}
inline bool Valid(const Json& v,bool settings) {
    const double version=v.Num("v");
    if(version<1. || version>Format || version!=std::floor(version))return false;
    const auto& type=v.Get("type").String;
    if(settings)return type=="settings" && v.Get("options").Tag==Kind::Object;
    if(type!="walk" || !Numbers(v.Get("eye"),5) || v.Get("name").Tag!=Kind::String)return false;
    if(v.Has("visited") && v.Get("visited").Tag!=Kind::List)return false;
    if(v.Has("mark") && v.Get("mark").Tag!=Kind::Object)return false;
    if(v.Has("doors") && v.Get("doors").Tag!=Kind::Object)return false;
    if(v.Has("route")){
        auto integer=[&v](const char* k,int mx){double x=v.Num(k,-1.);return x>=0. && x<=mx && x==std::floor(x);};
        if(!integer("route",17)||!integer("actor",17)||!integer("phase",2)||v.Get("beat").String.empty())return false;
    }
    return true;
}
Text Digest(const Text& bytes);
inline bool Unpack(View packet,bool settings,Json& value){
    Json envelope;
    if(!Reader(packet).Parse(envelope))return false;
    const auto& body=envelope.Get("body").String;
    const auto& hash=envelope.Get("digest").String;
    if(body.empty() || hash.size()!=64 || Digest(body)!=hash)return false;
    return Reader(body).Parse(value) && Valid(value,settings);
}
inline Text Pack(const Json& value,bool settings) {
    Text body,packet;
    if(!Valid(value,settings) || !Encode(value,body))return {};
    auto hash=Digest(body);
    if(hash.size()!=64)return {};
    Json envelope=Object();
    envelope["digest"]=std::move(hash);
    envelope["body"]=std::move(body);
    return Encode(envelope,packet)?packet:Text{};
}
struct Result {
    Json Data;
    bool Found=false,Damaged=false,Legacy=false,Backup=false,Temporary=false;
};
struct Store {
    std::wstring Main,Legacy;
    // Slot -1 is preferences, 0 is auto, 1..3 are manual.
    bool Prepare() const;
    Result Load(int slot) const;
    bool Commit(int slot,const Json& body) const;
};
} // namespace RubyVault
