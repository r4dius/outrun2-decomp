#include "storage.hpp"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif
namespace fs=std::filesystem;
using namespace outrun::ps5_runtime;
namespace {
unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"PS5 storage line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
void put(const fs::path& p,const char* data){fs::create_directories(p.parent_path());std::ofstream f(p);f<<data;CHECK(bool(f));}
// The same path whatever its separators (the test also runs on the Windows host).
bool same(const fs::path& a,const fs::path& b){return a.lexically_normal()==b.lexically_normal();}
std::string read(const fs::path& p){std::ifstream f(p);return {std::istreambuf_iterator<char>(f),{}};}
}
int main(){
    const auto root=fs::temp_directory_path()/("or2-ps5-storage-"+std::to_string(getpid()));
    CHECK(!fs::exists(root));const auto old=root/"legacy",newer=root/"newer",home=root/"PPSA99106/user";
    put(old/"options.ini","old options");put(old/"SaveGame/profile.dat","save");put(old/"vulkan-pipelines.cache","pipelines");
    put(old/"OR2006C2C.cache","exe");put(old/"retail-root.txt","data root");put(old/"runtime.log","old log");
    put(old/"radv-shader-cache/mesa_shader_cache_db/part0","driver cache");
    put(newer/"SaveGame/profile.dat","different save");put(newer/"SaveGame/another.dat","second");
    put(home/"options.ini","current options");
    prepare_user_storage(home.string(),{old.string(),newer.string(),(root/"absent").string()});
    CHECK(read(home/"options.ini")=="current options");CHECK(read(home/"savegame/profile.dat")=="save");
    CHECK(read(home/"savegame/another.dat")=="second");CHECK(!fs::exists(home/"cache/vulkan-pipelines.cache"));
    CHECK(!fs::exists(home/"cache/OR2006C2C.cache"));CHECK(!fs::exists(home/"cache/radv/mesa_shader_cache_db"));CHECK(!fs::exists(home/"runtime.log"));
    CHECK(fs::is_directory(home/"cache/radv"));CHECK(fs::exists(home/".legacy-import-complete"));
    CHECK(read(old/"options.ini")=="old options"&&read(old/"SaveGame/profile.dat")=="save");
    // Idempotence: old files cannot resurrect a later reset or deleted save.
    fs::remove(home/"savegame/another.dat");put(home/"savegame/profile.dat","new save");
    prepare_user_storage(home.string(),{old.string(),newer.string()});
    CHECK(read(home/"savegame/profile.dat")=="new save");CHECK(!fs::exists(home/"savegame/another.dat"));
    CHECK(!fs::exists(root/"absent"));
    const auto original_cwd=fs::current_path();
    configure_storage(home.string());
    CHECK(fs::current_path()==original_cwd);
    CHECK(same(std::getenv("OR2_VK_CACHE"),home/"cache/vulkan-pipelines.cache"));
    CHECK(same(std::getenv("MESA_SHADER_CACHE_DIR"),home/"cache/radv"));
    // Migration refuses symbolic links in old saves and retries incomplete work.
    const auto links=root/"links",retry=root/"retry";put(root/"outside.txt","outside");
    fs::create_directories(links/"SaveGame");
    // Windows makes symbolic links only with Developer Mode or elevation: that half is skipped there.
    std::error_code link_error;fs::create_symlink(root/"outside.txt",links/"SaveGame/link.dat",link_error);
    if(!link_error){
        prepare_user_storage(retry.string(),{links.string()});
        CHECK(!fs::exists(retry/"savegame/link.dat"));CHECK(!fs::exists(retry/".legacy-import-complete"));
        fs::remove(links/"SaveGame/link.dat");
    }else std::fprintf(stderr,"[ps5-storage] no symbolic links here (%s): refusal case skipped\n",link_error.message().c_str());
    put(links/"SaveGame/link.dat","regular save");
    prepare_user_storage(retry.string(),{links.string()});CHECK(read(retry/"savegame/link.dat")=="regular save");
    CHECK(fs::exists(retry/".legacy-import-complete"));CHECK(read(root/"outside.txt")=="outside");
#ifdef _WIN32
    _putenv_s("OR2_PS5_HOME","");
#else
    unsetenv("OR2_PS5_HOME");
#endif
    CHECK(same(storage_home(0,nullptr),original_cwd));
    // A relocated executable must resolve its own storage even when the
    // launcher starts it from an unrelated working directory.
    std::string executable=(root/"moved game/bin/eboot.bin").string();
    char* launch[]{executable.data()};
    CHECK(same(title_directory(1,launch),root/"moved game/bin"));
    CHECK(same(storage_home(1,launch),root/"moved game/bin"));
    std::string relative="--home=profiles/test";char* custom[]{executable.data(),relative.data()};
    CHECK(same(storage_home(2,custom),root/"moved game/bin/profiles/test"));
    // An absolute --home is kept as given (on the Windows host an absolute path has a drive).
    const fs::path absolute_home=root/"custom-title/user";
    std::string a0="test",a1="--home="+absolute_home.string();char* args[]{a0.data(),a1.data()};
    CHECK(same(storage_home(2,args),absolute_home));
    // Older installs wrote in user/: what is missing at the title root comes
    // from there once; the root wins and user/ is never created.
    const auto title=root/"title";
    put(title/"user/options.ini","user options");put(title/"user/SaveGame/profile.dat","user save");
    put(title/"user/cache/vulkan-pipelines.cache","user pipelines");put(title/"user/render-thread.txt","0");
    put(title/"savegame/profile.dat","root save");put(title/"user/textures/load/A_1x1.dds","pack");
    put(title/"user/arcade/x.gz","old arcade");put(title/"arcade/y.gz","root arcade");
    prepare_user_storage(title.string(),legacy_user_folders(title.string()));
    CHECK(read(title/"options.ini")=="user options");CHECK(read(title/"savegame/profile.dat")=="root save");
    CHECK(!fs::exists(title/"cache/vulkan-pipelines.cache"));CHECK(read(title/"render-thread.txt")=="0");
    CHECK(read(title/"user/options.ini")=="user options");
    CHECK(read(title/"textures/load/A_1x1.dds")=="pack");CHECK(!fs::exists(title/"user/textures"));
    CHECK(read(title/"user/arcade/x.gz")=="old arcade");CHECK(!fs::exists(title/"arcade/x.gz"));
    const auto fresh=root/"fresh";fs::create_directories(fresh);
    prepare_user_storage(fresh.string(),legacy_user_folders(fresh.string()));
    CHECK(!fs::exists(fresh/"user"));CHECK(!fs::exists(fresh/"SaveGame"));CHECK(fs::is_directory(fresh/"cache/radv"));
    fs::remove_all(root);std::printf("ps5_storage: %u checks; isolated migration, preservation, retries and cache paths\n",checks);
}
