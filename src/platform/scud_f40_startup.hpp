#pragma once
#include <string>
namespace outrun::platform {
struct RetailAssetStore;
// Returns true only after publishing a new archive. Failure remains optional.
bool prepare_scud_f40_archive(const RetailAssetStore&,std::string& message);
}
