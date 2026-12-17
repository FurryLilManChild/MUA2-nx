/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2020 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 *
 * @modified    Tom Clay, 2026 - Adapted for ReXGlue runtime
 */

#include <rex/filesystem/devices/stfs_container_entry.h>
#include <rex/filesystem/devices/stfs_container_file.h>

#include <atomic>
#include <map>

#include <rex/logging.h>
#include <rex/math.h>

namespace rex::filesystem {

StfsContainerEntry::StfsContainerEntry(Device* device, Entry* parent, const std::string_view path,
                                       MultiFileHandles* files)
    : Entry(device, parent, path), files_(files), data_offset_(0), data_size_(0), block_(0) {}

StfsContainerEntry::~StfsContainerEntry() = default;

std::unique_ptr<StfsContainerEntry> StfsContainerEntry::Create(Device* device, Entry* parent,
                                                               const std::string_view name,
                                                               MultiFileHandles* files) {
  auto path = rex::string::utf8_join_guest_paths(parent->path(), name);
  auto entry = std::make_unique<StfsContainerEntry>(device, parent, path, files);

  return std::move(entry);
}

X_STATUS StfsContainerEntry::Open(uint32_t desired_access, File** out_file) {
  // mua2-nx (2026-12-08): the first files a game opens inside a package (DLC, read in place), so a log shows that the
  // game reads its content and not only its header.
  static std::atomic<uint32_t> logged{0};
  if (logged.fetch_add(1, std::memory_order_relaxed) < 16)
    REXFS_INFO("[stfs] open '{}' ({} bytes) inside a package", path(), data_size_);
  *out_file = new StfsContainerFile(desired_access, this);
  return X_STATUS_SUCCESS;
}

}  // namespace rex::filesystem
