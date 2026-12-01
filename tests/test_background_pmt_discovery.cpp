#include "platform/background_pmt_discovery.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
int main(int argc,char** argv){namespace fs=std::filesystem;using namespace outrun::platform;unsigned checks=0;auto check=[&](bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL background discovery %u\n",checks);std::exit(1);}};
 const auto base=fs::absolute("background-pmt-discovery-fixture");check(!fs::exists(base));fs::create_directories(base/"eNv/deeper");fs::create_directories(base/"unrelated");
 for(const auto* name:{"root_pmt.sz","eNv/shared_PMT.SZ","eNv/not_pmt.bin","eNv/deeper/skipped_pmt.sz","unrelated/skipped_pmt.sz"}){std::ofstream output(base/name);output<<'x';}
 std::error_code error;auto files=background_pmt_files(base,true,error);check(!error&&files.size()==2);check(files[0].filename()=="shared_PMT.SZ");check(files[1].filename()=="root_pmt.sz");
 files=background_pmt_files(base,false,error);check(!error&&files.size()==1&&files[0].filename()=="root_pmt.sz");
 const auto relocated=base.parent_path()/"background-pmt-discovery-relocated";check(!fs::exists(relocated));fs::rename(base,relocated);files=background_pmt_files(relocated,true,error);check(!error&&files.size()==2&&files[0].parent_path()==relocated/"eNv");
 files=background_pmt_files(base,true,error);check(bool(error)&&files.empty());error.clear();
 for(const auto* name:{"root_pmt.sz","eNv/shared_PMT.SZ","eNv/not_pmt.bin","eNv/deeper/skipped_pmt.sz","unrelated/skipped_pmt.sz"})check(fs::remove(relocated/name));
 for(const auto* name:{"eNv/deeper","eNv","unrelated",""})check(fs::remove(relocated/name));
 if(argc>1){auto owned=background_pmt_files(fs::path(argv[1])/"BK",true,error);check(!error&&!owned.empty());unsigned environments=0;for(const auto& p:owned)if(p.parent_path().filename()=="ENV")++environments;check(environments==2);std::printf("Owned background discovery: %zu files, %u shared environments\n",owned.size(),environments);}
 std::printf("Background PMT discovery: %u fixture, case, depth, relocation and error checks\n",checks);
}
