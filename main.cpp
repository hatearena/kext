#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace fs = std::filesystem;

#pragma pack(push, 1)
struct PakHeader {
  char id[4];
  int dirOffset;
  int dirLength;
};

struct PakEntry {
  char name[56];
  int offset;
  int length;
};
#pragma pack(pop)

bool readFile(const std::string &path, std::vector<char> &out) {
  std::ifstream file(path, std::ios::binary);
  if (!file)
    return false;

  file.seekg(0, std::ios::end);
  size_t size = file.tellg();
  file.seekg(0, std::ios::beg);

  out.resize(size);
  file.read(out.data(), size);
  return true;
}

bool extractPak(const std::string &pakPath, const std::string &outDir) {
  std::ifstream file(pakPath, std::ios::binary);
  if (!file) {
    std::cerr << "Failed to open PAK file\n";
    return false;
  }

  PakHeader header{};
  file.read(reinterpret_cast<char *>(&header), sizeof(header));

  if (std::strncmp(header.id, "PACK", 4) != 0) {
    std::cerr << "Not a valid PAK file\n";
    return false;
  }

  int numFiles = header.dirLength / sizeof(PakEntry);

  file.seekg(header.dirOffset, std::ios::beg);

  std::vector<PakEntry> entries(numFiles);
  file.read(reinterpret_cast<char *>(entries.data()), header.dirLength);

  fs::create_directories(outDir);

  for (const auto &e : entries) {
    std::string filename(e.name);

    std::string outPath = outDir + "/" + filename;
    fs::create_directories(fs::path(outPath).parent_path());

    std::ifstream pak(pakPath, std::ios::binary);
    pak.seekg(e.offset);

    std::vector<char> buffer(e.length);
    pak.read(buffer.data(), e.length);

    std::ofstream out(outPath, std::ios::binary);
    out.write(buffer.data(), e.length);

    std::cout << "Extracted: " << filename << "\n";
  }

  return true;
}

int main(int argc, char **argv) {
  if (argc < 3) {
    std::cout << "usage: kext <file.pak> <output_dir>\n";
    return 1;
  }

  std::string pakFile = argv[1];
  std::string outDir = argv[2];

  if (!extractPak(pakFile, outDir)) {
    std::cerr << "Extraction failed\n";
    return 1;
  }

  std::cout << "Done.\n";
  return 0;
}
