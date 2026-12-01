#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace outrun::platform {
// An accepted open, rather than a filename to reopen when a transfer finishes.
// The first poll submits the read and can also observe its completion. Worker
// jobs retain their own ownership if a caller unloads the file while pending.
class FileReadRequest {
public:
    virtual ~FileReadRequest()=default;
    // 0 pending, 1 bytes ready, -1 failed. Completion is consumed once.
    virtual int poll_read(std::vector<std::uint8_t>& bytes,std::string& error)=0;
};
using OpenedReadFile=std::shared_ptr<FileReadRequest>;
}
