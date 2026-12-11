#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#include "storage.hpp"

namespace fs = std::filesystem;

fs::path getTempPath()
{
  std::random_device rd;

  fs::path tempPath;
  do
  {
    tempPath = fs::temp_directory_path() / ("ActivityRecorder-" + std::to_string(rd()));
  }
  while(!fs::create_directory(tempPath));

  return tempPath;
}

void saveTextWritesContentToFile(const std::string &textFile, const std::string &text)
{
  fs::path tempPath = getTempPath();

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

void saveTextAppendsContentToFile(const std::string &textFile, std::vector<std::string> &keyPresses)
{
  fs::path tempPath = getTempPath();
  StorageManager storagemanager = StorageManager{tempPath};
  bool allDone = true;

  // To be implemented later
  // keyPresses = transform(keyPresses)

  for(auto &text : keyPresses)
  {
    bool result = storagemanager.saveText(textFile, text);
    if (!result)
    {
      allDone = false;
    }
  }

  assert(allDone);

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
      int index = 0;
      while(std::getline(file, actual))
      {
        assert(actual == keyPresses[index++]);
      }

      file.close();
    }

    fs::remove_all(tempPath);
}

void zeroPeriodInitiallization()
{
  std::string message;
  const std::string req_error = "timeSpan can't be 0 or less than 0.";

  fs::path tempPath = getTempPath();
  try{
    StorageManager storagemanager = StorageManager(tempPath, std::chrono::hours{0});
  } catch(const std::runtime_error &e)
  {
    message = e.what();
  }
  fs::remove_all(tempPath);
  assert(message == req_error);
}

void negativePeriodInitiallization(int period = -1)
{
  std::string message;
  const std::string req_error = "timeSpan can't be 0 or less than 0.";

  fs::path tempPath = getTempPath();
  try{
    StorageManager storagemanager = StorageManager(tempPath, std::chrono::hours{period});
  } catch(const std::runtime_error &e)
  {
    message = e.what();
  }
  fs::remove_all(tempPath);
  assert(message == req_error);
}


void positivePeriodInitiallization(int period = 1)
{
  std::string message;
  const std::string req_error = "timeSpan can't be 0 or less than 0.";

  fs::path tempPath = getTempPath();
  try{
    StorageManager storagemanager = StorageManager(tempPath, std::chrono::hours{period});
  } catch(const std::runtime_error &e)
  {
    fs::remove_all(tempPath);
    assert(false);
  }
  fs::remove_all(tempPath);
  assert(true);
}




int main()
{
  zeroPeriodInitiallization();
  negativePeriodInitiallization();
  positivePeriodInitiallization();

  saveTextWritesContentToFile("text.txt", "text");
  std::vector<std::string> keyPresses = {"A", "B", "C", "D", "ENTER"};
  // saveTextAppendsContentToFile("text.txt", keyPresses);
}
