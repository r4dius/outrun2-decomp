#include "storage.hpp"
#include <cstdio>
#include <cerrno>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#ifndef _WIN32
#include <unistd.h>
#endif

namespace outrun::ps5_runtime {
namespace fs=std::filesystem;
namespace {
int set_environment(const char* name,const char* value){
#ifdef _WIN32
    return _putenv_s(name,value);
#else
    return setenv(name,value,1);
#endif
}
[[maybe_unused]] bool within(const fs::path& path,const fs::path& root){
    const auto p=path.lexically_normal(),r=root.lexically_normal();
    auto i=p.begin();for(auto j=r.begin();j!=r.end();++j,++i)if(i==p.end()||*i!=*j)return false;
    return true;
}
bool copy_missing(const fs::path& from,const fs::path& to){
    std::error_code ec;
    const auto status=fs::symlink_status(from,ec);
    if(ec==std::errc::no_such_file_or_directory||status.type()==fs::file_type::not_found)return true;
    if(ec||fs::is_symlink(status))return false;
    if(fs::is_directory(status)){
        fs::create_directories(to,ec);if(ec)return false;
        fs::directory_iterator it(from,ec),end;if(ec)return false;
        for(;it!=end;it.increment(ec)){
            if(ec||!copy_missing(it->path(),to/it->path().filename()))return false;
        }
        return !ec;
    }
    if(!fs::is_regular_file(status))return false;
    if(fs::exists(to,ec))return !ec;
    fs::create_directories(to.parent_path(),ec);if(ec)return false;
    auto temporary=to;temporary+=".migrating";
    fs::copy_file(from,temporary,fs::copy_options::overwrite_existing,ec);if(ec)return false;
    fs::rename(temporary,to,ec);return !ec;
}
}
std::string title_directory(int argc,char** argv){
#ifdef OR2_PS5_NATIVE_TITLE
    // The OS mounts this title's own executable directory at /app0: the title
    // folder of an FTP folder install (/data/homebrew/<title ID>), writable.
    // A pkg install mounts the installed app there, read-only, and the game data
    // cannot be inside the package: the title then uses its homebrew folder
    // /data/homebrew/<title ID> (game at the root, arcade files in
    // arcade/, written files at the root), the same layout as a folder install.
    (void)argc;(void)argv;
    static const std::string directory=[]{
        if(::access("/app0",W_OK)==0)return std::string("/app0");
        std::string id="PPSA99106";
        if(std::ifstream param{"/app0/sce_sys/param.json"}){
            const std::string text((std::istreambuf_iterator<char>(param)),std::istreambuf_iterator<char>());
            const auto key=text.find("\"titleId\"");
            const auto open=key==std::string::npos?key:text.find('"',text.find(':',key)+1);
            const auto close=open==std::string::npos?open:text.find('"',open+1);
            if(close!=std::string::npos&&close-open==10)id=text.substr(open+1,9);
        }
        std::fprintf(stdout,"[ps5-storage] /app0 is read-only (pkg install): title folder /data/homebrew/%s\n",id.c_str());
        return "/data/homebrew/"+id;
    }();
    return directory;
#else
    if(argc>0&&argv&&argv[0]&&*argv[0]){
        const fs::path executable(argv[0]);
        if(executable.has_parent_path())return fs::absolute(executable).parent_path().lexically_normal().string();
    }
    return fs::current_path().string();
#endif
}
std::string storage_home(int argc,char** argv){
    // Everything the title writes (options.ini, SaveGame/, logs, caches) goes at
    // the title folder's root, beside eboot.bin, as beside the PC exe.
    const fs::path title=title_directory(argc,argv);
    const auto* value=std::getenv("OR2_PS5_HOME");
    std::string home=value&&*value?value:title.string();
    for(int i=1;i<argc;++i)if(argv&&argv[i]&&std::string(argv[i]).rfind("--home=",0)==0)home=argv[i]+7;
    if(home.empty())throw std::runtime_error("empty PS5 user directory");
    const auto path=(fs::path(home).is_absolute()?fs::path(home):title/home).lexically_normal();
#ifdef OR2_PS5_PAYLOAD
    if(!path.is_absolute()||!within(path,title))
        throw std::runtime_error("PS5 user directory must be inside the launched title directory");
#endif
    return path.string();
}
std::vector<std::string> legacy_user_folders(const std::string& title){
    // Older installs wrote in user/ (then OutRunPS5/): files missing at the
    // root are copied from there once, never overwriting, never creating them.
    return {title+"/user",title+"/OutRunPS5"};
}
void prepare_user_storage(const std::string& home,const std::vector<std::string>& legacy,const std::string& title){
    std::error_code ec;
#ifdef OR2_PS5_PAYLOAD
    // A path override or symlink must not redirect writes outside this title.
    const auto root=fs::weakly_canonical(title.empty()?title_directory(0,nullptr):title,ec);
    if(ec)throw std::runtime_error("cannot resolve PS5 title directory: "+ec.message());
    const auto target=fs::weakly_canonical(home,ec);
    if(ec||!within(target,root))throw std::runtime_error("PS5 user directory escapes the title directory");
#else
    (void)title;
#endif
    for(const char* sub:{"/cache","/cache/radv"}){   // savegame/: platform::save_folder
        fs::create_directories(home+sub,ec);
        if(ec)throw std::runtime_error("cannot create PS5 user storage: "+ec.message());
    }
    // Big folders of older installs (HD packs, arcade files) are moved, not
    // copied, and only when the destination does not exist yet.
    for(const auto& old:legacy)for(const char* name:{"textures","arcade"}){
        const auto from=fs::path(old)/name,to=fs::path(home)/name;
        if(fs::path(old).lexically_normal()==fs::path(home).lexically_normal())continue;
        if(fs::is_directory(fs::symlink_status(from,ec))&&!fs::exists(fs::symlink_status(to,ec))){
            fs::rename(from,to,ec);
            if(ec)std::fprintf(stderr,"[ps5-storage] cannot move %s to %s: %s\n",from.string().c_str(),to.string().c_str(),ec.message().c_str());
        }
    }
    const fs::path marker=fs::path(home)/".legacy-import-complete";
    if(fs::exists(marker,ec))return;
    bool complete=true;
    for(const auto& old:legacy){
        if(fs::path(old).lexically_normal()==fs::path(home).lexically_normal())continue;
        // Settings, saves (savegame/: platform/game_folder.hpp) and flags. Caches are not taken
        // over: cache/ is rebuilt (the prepared EXE from the player's EXE, shaders in the menus).
        for(const char* name:{"options.ini","retail-root.txt","render-thread.txt","profile-renderer.flag"})
            complete=copy_missing(fs::path(old)/name,fs::path(home)/name)&&complete;
        complete=copy_missing(fs::path(old)/"SaveGame",fs::path(home)/"savegame")&&complete;
    }
    if(complete){std::ofstream done(marker);done<<"Imported missing files only. Legacy sources were preserved.\n";}
    else std::fprintf(stderr,"[ps5-storage] legacy import incomplete; missing files will be retried next launch\n");
}
bool prepare_native_storage(int argc,char** argv,std::string& home) noexcept{
    // Runtime streams are opened only after this boundary. Keep an independent
    // title-local boot report so an early error survives the shell closing us.
    std::FILE* boot=nullptr;
    const char* phase="resolve user directory";
    const auto report=[&](const char* message){
        if(boot){std::fprintf(boot,"[ps5-storage] %s: %s\n",phase,message);std::fflush(boot);}
    };
    bool ok=false;
    try{
        const auto title=title_directory(argc,argv);
#ifdef OR2_PS5_PAYLOAD
        boot=std::fopen((title+"/startup.log").c_str(),"wb");
#endif
        report("begin");home=storage_home(argc,argv);report(home.c_str());
        phase="create folders and import user files";report("begin");
        prepare_user_storage(home,legacy_user_folders(title),title);
        report("complete");phase="configure absolute cache paths";report("begin");
        configure_storage(home);report("complete");ok=true;
    }catch(const std::exception& e){report(e.what());std::fprintf(stderr,"PS5 storage (%s): %s\n",phase,e.what());}
     catch(...){report("unknown exception");std::fprintf(stderr,"PS5 storage (%s): unknown exception\n",phase);}
    if(boot)std::fclose(boot);
    return ok;
}
void configure_storage(const std::string& home){
    const auto cache=home+"/cache",pipeline=cache+"/vulkan-pipelines.cache",radv=cache+"/radv";
    const struct {const char* name;const char* value;} variables[]{
        {"OR2_VK_CACHE",pipeline.c_str()},{"OR2_PS5_VK_CACHE",pipeline.c_str()},
        {"MESA_SHADER_CACHE_DIR",radv.c_str()},{"MESA_GLSL_CACHE_DIR",radv.c_str()},{"XDG_CACHE_HOME",cache.c_str()}};
    for(const auto& v:variables)if(set_environment(v.name,v.value))
        throw std::runtime_error(std::string("cannot set ")+v.name+": "+std::strerror(errno));
    // Native titles can refuse chdir with EPERM. Every writable path is
    // explicit, so storage setup must never depend on changing process cwd.
    std::fprintf(stdout,"[ps5-storage] user=%s pipelines=%s radv=%s\n",home.c_str(),pipeline.c_str(),radv.c_str());
}
}
