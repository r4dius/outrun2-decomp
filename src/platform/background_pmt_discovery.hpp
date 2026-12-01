#pragma once
#include <filesystem>
#include <string>
#include <vector>
namespace outrun::platform {
// Discovery stays within the selected folder and its actual ENV child. Shared
// background environments must be requested before speculative root models.
inline std::vector<std::filesystem::path> background_pmt_files(const std::filesystem::path& root,bool include_environment,std::error_code& error){
    std::vector<std::filesystem::path> files,environments;
    auto lower=[](std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;};
    auto scan=[&](const std::filesystem::path& directory,bool discover_environment,auto& output){
        std::filesystem::directory_iterator it(directory,error),end;
        for(;!error&&it!=end;it.increment(error)){
            const auto name=lower(it->path().filename().string());std::error_code status;
            if(discover_environment&&name=="env"&&it->is_directory(status))environments.push_back(it->path());
            else if(name.size()>=7&&name.compare(name.size()-7,7,"_pmt.sz")==0&&it->is_regular_file(status))output.push_back(it->path());
            if(status){error=status;break;}
        }
    };
    scan(root,include_environment,files);
    if(error)return files;
    std::vector<std::filesystem::path> result;
    for(const auto& directory:environments){scan(directory,false,result);if(error)break;}
    result.insert(result.end(),files.begin(),files.end());return result;
}
}
