#include "RubyCabinetCodec.h"
#include <filesystem>

#if !defined(RUBY_CABINET_STANDALONE)
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#else
#define NOMINMAX
#include <windows.h>
#endif
#include <bcrypt.h>

// All Windows calls are explicit wide-character APIs. No save string is used
// as a path component. There is no fallback write to the old user directory.
namespace RubyVault
{
Text Digest(const Text& bytes) {
    if(bytes.size()>MaxBytes)return {};
    BCRYPT_ALG_HANDLE provider=nullptr;
    if(BCryptOpenAlgorithmProvider(&provider,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};
    unsigned char out[32]{};
    auto* raw=reinterpret_cast<unsigned char*>(const_cast<char*>(bytes.data()));
    BCRYPT_HASH_HANDLE handle=nullptr;
    auto status=BCryptCreateHash(provider,&handle,nullptr,0,nullptr,0,0);
    if(status>=0)status=BCryptHashData(handle,raw,static_cast<ULONG>(bytes.size()),0);
    if(status>=0)status=BCryptFinishHash(handle,out,32,0);
    if(handle)BCryptDestroyHash(handle);
    BCryptCloseAlgorithmProvider(provider,0);
    if(status<0)return {};
    Text hash;
    hash.reserve(64);
    for(auto c:out) {
        hash.push_back(HexDigits[c>>4]);
        hash.push_back(HexDigits[c&15]);
    }
    return hash;
}

namespace Disk
{
using Path=std::filesystem::path;
static Path File(const std::wstring& root,int n) {
    constexpr const wchar_t* Names[]={L"preferences.json",L"auto.json",L"slot_1.json",L"slot_2.json",L"slot_3.json"};
    return Path(root)/Names[n+1];
}
static bool Exists(const Path& p) {
    return GetFileAttributesW(p.c_str())!=INVALID_FILE_ATTRIBUTES;
}
static bool Read(const Path& p,bool settings,Json& out) {
    HANDLE h=CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                         OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER length{};
    const bool valid=GetFileSizeEx(h,&length) && length.QuadPart>0 && length.QuadPart<=std::int64_t(MaxBytes);
    Text data;
    DWORD got=0;
    if(valid)data.resize(static_cast<std::size_t>(length.QuadPart));
    const bool ok=valid && ReadFile(h,data.data(),DWORD(data.size()),&got,nullptr) && got==data.size();
    CloseHandle(h);
    if(!ok || MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,data.data(),int(data.size()),nullptr,0)<=0)return false;
    return Unpack(data,settings,out);
}
static bool Swap(const Path& source,const Path& dest) {
    return MoveFileExW(source.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
static bool Stage(const Path& p,const Text& packet) {
    // Delete a stale staging *link* before writing. CREATE_NEW cannot follow
    // a stale hard link or symlink to a primary or legacy file.
    if(Exists(p) && !DeleteFileW(p.c_str()))return false;
    HANDLE h=CreateFileW(p.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    DWORD count=0;
    const bool ok=WriteFile(h,packet.data(),DWORD(packet.size()),&count,nullptr)
                  && count==packet.size() && FlushFileBuffers(h);
    return CloseHandle(h) && ok;
}
}

bool Store::Prepare() const {
    if(Main.empty())return false;
    std::error_code ec;
    std::filesystem::create_directories(Main,ec);
    if(ec)return false;
    if(!Legacy.empty() && Disk::Exists(Legacy) && std::filesystem::equivalent(Main,Legacy,ec))return false;
    return !ec;
}
Result Store::Load(int slot) const {
    Result result;
    if(slot< -1 || slot>3)return result;
    for(int area=0;area<2;++area){
        const auto& root=area?Legacy:Main;
        if(root.empty())continue;
        const auto p=Disk::File(root,slot).native();
        for(const wchar_t* suffix:{L"",L".bak",L".tmp"}){
            const Disk::Path candidate(p+suffix);
            if(!Disk::Exists(candidate))continue;
            Json value;
            if(!Disk::Read(candidate,slot==-1,value)){
                result.Damaged=true;
                continue;
            }
            result.Data=std::move(value);
            result.Found=true;
            result.Damaged=false;
            result.Legacy=area==1;
            result.Backup=suffix[0] && suffix[1]=='b';
            result.Temporary=suffix[0] && suffix[1]=='t';
            return result;
        }
    }
    return result;
}
bool Store::Commit(int slot,const Json& body) const {
    if(slot< -1 || slot>3 || !Prepare())return false;
    const bool settings=slot==-1;
    const auto packet=Pack(body,settings);
    if(packet.empty())return false;
    const auto path=Disk::File(Main,slot).native();
    const auto tmp=path+L".tmp",backup=path+L".bak",stage=path+L".incoming";
    Json verified;
    if(!Disk::Stage(stage,packet) || !Disk::Read(stage,settings,verified))return false;
    const bool primary=Disk::Read(path,settings,verified);
    if(!primary && !Disk::Read(backup,settings,verified) && Disk::Read(tmp,settings,verified))
        if(!Disk::Swap(tmp,backup))return false;
    if(!Disk::Swap(stage,tmp))return false;
    if(primary && !Disk::Swap(path,backup))return false;
    return Disk::Swap(tmp,path);
}
} // namespace RubyVault
#if !defined(RUBY_CABINET_STANDALONE)
#include "Windows/HideWindowsPlatformTypes.h"
#endif

