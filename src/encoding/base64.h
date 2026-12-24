#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Base64 as RFC 4648 section 4 defines it: the standard alphabet, always padded with '='.
std::string base64Encode(const std::vector<std::byte>& bytes);

// Throws std::runtime_error if text isn't base64: a wrong length, a character outside the alphabet
// (spaces and line breaks included), or a '=' anywhere but at the end.
std::vector<std::byte> base64Decode(const std::string& text);
