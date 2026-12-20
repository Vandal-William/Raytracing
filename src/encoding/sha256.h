#pragma once

#include <cstddef>
#include <string>
#include <vector>

// The SHA-256 hash of bytes (FIPS 180-4), as 64 lowercase hexadecimal digits.
std::string sha256Hex(const std::vector<std::byte>& bytes);
