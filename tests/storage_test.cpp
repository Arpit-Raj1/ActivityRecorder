#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include "storage.hpp"

namespace fs = std::filesystem;

void saveTextWritesContentToFile()
{
  std::random_device rd;

  std::string textFile = "text.txt";
  std::string text = "text2";

  fs::path tempPath;
  do
  {
    tempPath = fs::temp_directory_path() / ("ActivityRecorder-" + std::to_string(rd()));
  }
  while(!fs::create_directory(tempPath));

  StorageManager storagemanager = StorageManager{tempPath};
  bool result = storagemanager.saveText(textFile, text);

  assert(result);


  fs::path filePath;

  for(auto const &dir_entry : fs::recursive_directory_iterator(tempPath/"data"))
  {
    if (dir_entry.path().filename() == textFile)
    {
      filePath = dir_entry;
      break;
    }
  }

  assert(fs::exists(filePath));

  std::ifstream file(filePath, std::ios::binary);
  if (!file.is_open())
  {
    std::cerr<<"failed to open "<< filePath <<"\n";
    assert(false);
  }
  else
  {
    std::string actual;
    std::getline(file, actual);
    assert(actual == text);
    file.close();
  }

  fs::remove_all(tempPath);


}

int main()
{
  saveTextWritesContentToFile();
}
